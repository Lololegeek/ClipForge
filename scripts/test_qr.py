"""Reads back, with OpenCV, the QR codes drawn by share_tests.

CLIPFORGE_TEST_OUTPUT=<folder> dist/ClipForge/share_tests.exe qrCodes
python scripts/test_qr.py <folder>      (needs opencv-python)
"""
import glob
import re
import sys

import cv2
import numpy as np

images = glob.glob(sys.argv[1] + "/qr-*.png")
bad = 0
for image in images:
    size = int(re.search(r"qr-(\d+)", image)[1])
    expected = "".join(chr(33 + (i * 37 + size) % 90) for i in range(size))  # same text as ShareTests::qrCodes
    read = cv2.QRCodeDetector().detectAndDecode(cv2.imdecode(np.fromfile(image, np.uint8), cv2.IMREAD_COLOR))[0]
    bad += read != expected
    print(size, "ok" if read == expected else f"read {read!r}")
sys.exit(1 if bad or not images else 0)
