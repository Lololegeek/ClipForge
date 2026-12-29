#!/usr/bin/env python3
"""Converts moondream/parakeet-ultra (safetensors, transformers names) to the ggml file whisper.cpp reads.

whisper.cpp only converts NeMo archives. Ultra has the architecture and the vocabulary of parakeet-tdt-0.6b-v3,
so everything that is not a weight (sizes, mel filters, window, tokens) comes from the official conversion of v3.

    python convert.py model.safetensors ggml-parakeet-tdt-0.6b-v3-f16.bin parakeet-ultra-f16.bin
    parakeet-quantize parakeet-ultra-f16.bin parakeet-ultra-q8_0.bin q8_0

The first 3 MB of the v3 file are enough. Needs numpy.
"""
import json
import re
import struct
import sys

import numpy as np

# transformers name -> whisper.cpp name
RENAMES = [
    (r"^encoder\.subsampling\.layers\.", "encoder.pre_encode.conv."),
    (r"^encoder\.subsampling\.linear\.", "encoder.pre_encode.out."),
    (r"\.conv\.norm\.", ".conv.batch_norm."),
    (r"\.self_attn\.bias_([uv])$", r".self_attn.pos_bias_\1"),
    (r"\.self_attn\.relative_k_proj\.", ".self_attn.linear_pos."),
    (r"\.self_attn\.o_proj\.", ".self_attn.linear_out."),
    (r"\.self_attn\.([qkv])_proj\.", r".self_attn.linear_\1."),
    (r"^decoder\.embedding\.", "decoder.prediction.embed."),
    (r"^decoder\.lstm\.", "decoder.prediction.dec_rnn.lstm."),
    (r"^decoder\.decoder_projector\.", "joint.pred."),
    (r"^encoder_projector\.", "joint.enc."),
    (r"^joint\.head\.", "joint.joint_net.2."),
]
TYPES = {"F32": np.float32, "F16": np.float16, "I64": np.int64}


def header_of(path):
    """Everything before the weights in a whisper.cpp Parakeet file."""
    with open(path, "rb") as f:
        head = f.read(3_000_000)
    at = 0

    def number():
        nonlocal at
        at += 4
        return struct.unpack_from("i", head, at - 4)[0]

    def skip(size):
        nonlocal at
        at += size

    sizes = [number() for _ in range(16)]
    if sizes[0] != 0x67676D6C or sizes[7] != 1:
        raise SystemExit("The reference must be the f16 file of parakeet-tdt-0.6b-v3.")
    skip(4 * number() * number())  # mel filters
    skip(4 * number())  # window
    skip(4 * sizes[14])  # durations
    for _ in range(number()):
        skip(number())
    return head[:at]


def tensors_of(path):
    with open(path, "rb") as f:
        size = struct.unpack("Q", f.read(8))[0]
        entries = json.loads(f.read(size))
    data = np.memmap(path, np.uint8, "r", 8 + size)
    entries.pop("__metadata__", None)
    return {
        name: data[e["data_offsets"][0] : e["data_offsets"][1]].view(TYPES[e["dtype"]]).reshape(e["shape"])
        for name, e in entries.items()
    }


def renamed(name):
    for pattern, new in RENAMES:
        name = re.sub(pattern, new, name)
    return name


def write(out, name, data):
    """Same shapes and types as convert-parakeet-to-ggml.py in whisper.cpp."""
    if "pre_encode.conv" in name and "bias" in name:
        data = data.reshape(1, -1, 1, 1)
    small = data.ndim < 2 or "bias" in name or "norm" in name or "depthwise_conv" in name or "pre_encode.conv" in name
    data = np.ascontiguousarray(data, np.float32 if small else np.float16)
    label = name.encode()
    out.write(struct.pack("iii", data.ndim, len(label), 0 if small else 1))
    out.write(struct.pack(f"{data.ndim}i", *reversed(data.shape)))
    out.write(label)
    out.write(data.tobytes())


def main(source, reference, target):
    tensors = {renamed(name): data for name, data in tensors_of(source).items() if not name.startswith("vad_head.")}
    with open(target, "wb") as out:
        out.write(header_of(reference))
        for name, data in tensors.items():
            if ".lstm.bias_ih_l" in name:
                continue  # folded into bias_h below
            if data.ndim != 4:
                data = data.squeeze()
            if ".lstm." in name:
                if ".bias_hh_l" in name:
                    data = data + tensors[name.replace("bias_hh_l", "bias_ih_l")]
                    name = name.replace("bias_hh_l", "bias_h_l")
                i, f, g, o = np.split(data, 4)  # whisper.cpp wants the three sigmoid gates side by side
                data = np.concatenate([i, f, o, g])
            write(out, name, data)
    print(f"{len(tensors)} tensors -> {target}")


if __name__ == "__main__":
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    main(*sys.argv[1:])
