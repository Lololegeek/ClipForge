#include "QrCode.h"
#include <array>
#include <cstdlib>
#include <limits>
// ISO/IEC 18004. Versions 1 to 6 have blocks of equal length and no version field, which keeps this short.
namespace cf {
namespace {
struct Layout {
    int data, ec, blocks; // bytes of data per block, of correction per block, number of blocks
};
constexpr std::array<Layout, 6> kMedium{{{16, 10, 1}, {28, 16, 1}, {44, 26, 1}, {32, 18, 2}, {43, 24, 2}, {27, 16, 4}}};

quint8 multiply(quint8 a, quint8 b) { // in GF(256), polynomial 0x11D
    int r = 0;
    for (int i = 7; i >= 0; --i)
        r = (r << 1) ^ ((r >> 7) * 0x11D) ^ (((b >> i) & 1) * a);
    return quint8(r);
}
QVector<quint8> correction(const QVector<quint8> &data, int length) {
    QVector<quint8> divisor(length, 0);
    divisor[length - 1] = 1;
    quint8 root = 1;
    for (int i = 0; i < length; ++i) {
        for (int j = 0; j < length; ++j) {
            divisor[j] = multiply(divisor[j], root);
            if (j + 1 < length)
                divisor[j] ^= divisor[j + 1];
        }
        root = multiply(root, 2);
    }
    QVector<quint8> rest(length, 0);
    for (quint8 byte : data) {
        const quint8 factor = byte ^ rest.first();
        rest.removeFirst();
        rest << 0;
        for (int j = 0; j < length; ++j)
            rest[j] ^= multiply(divisor[j], factor);
    }
    return rest;
}
QVector<quint8> codewords(const QByteArray &text, const Layout &layout) {
    QVector<bool> bits;
    auto put = [&bits](int value, int length) {
        for (int i = length - 1; i >= 0; --i)
            bits << bool((value >> i) & 1);
    };
    put(4, 4); // byte mode
    put(int(text.size()), 8);
    for (char c : text)
        put(quint8(c), 8);
    const int capacity = layout.data * layout.blocks * 8;
    put(0, std::min(4, capacity - int(bits.size())));
    while (bits.size() % 8)
        bits << false;
    for (int pad = 0xEC; bits.size() < capacity; pad ^= 0xEC ^ 0x11)
        put(pad, 8);
    QVector<QVector<quint8>> data(layout.blocks), ec(layout.blocks);
    for (int b = 0; b < layout.blocks; ++b) {
        for (int i = 0; i < layout.data; ++i) {
            quint8 byte = 0;
            for (int k = 0; k < 8; ++k)
                byte = quint8(byte << 1 | int(bits[(b * layout.data + i) * 8 + k]));
            data[b] << byte;
        }
        ec[b] = correction(data[b], layout.ec);
    }
    QVector<quint8> out;
    for (int i = 0; i < layout.data; ++i)
        for (const auto &block : data)
            out << block[i];
    for (int i = 0; i < layout.ec; ++i)
        for (const auto &block : ec)
            out << block[i];
    return out;
}
class Matrix {
  public:
    explicit Matrix(int size) : size(size), dark(size * size, false), fixed(size * size, false) {}
    int size;
    QVector<bool> dark, fixed;
    void set(int x, int y, bool on) {
        dark[y * size + x] = on;
        fixed[y * size + x] = true;
    }
    void finder(int cx, int cy) {
        for (int dy = -4; dy <= 4; ++dy)
            for (int dx = -4; dx <= 4; ++dx) {
                const int x = cx + dx, y = cy + dy, ring = std::max(std::abs(dx), std::abs(dy));
                if (x >= 0 && x < size && y >= 0 && y < size)
                    set(x, y, ring != 2 && ring != 4);
            }
    }
    void format(int mask) {
        const int data = mask; // medium correction is 00
        int rest = data;
        for (int i = 0; i < 10; ++i)
            rest = (rest << 1) ^ ((rest >> 9) * 0x537);
        const int bits = (data << 10 | rest) ^ 0x5412;
        auto bit = [bits](int i) { return bool((bits >> i) & 1); };
        for (int i = 0; i <= 5; ++i)
            set(8, i, bit(i));
        set(8, 7, bit(6));
        set(8, 8, bit(7));
        set(7, 8, bit(8));
        for (int i = 9; i < 15; ++i)
            set(14 - i, 8, bit(i));
        for (int i = 0; i < 8; ++i)
            set(size - 1 - i, 8, bit(i));
        for (int i = 8; i < 15; ++i)
            set(8, size - 15 + i, bit(i));
        set(8, size - 8, true);
    }
    void patterns(int version) {
        for (int i = 0; i < size; ++i) {
            set(6, i, i % 2 == 0);
            set(i, 6, i % 2 == 0);
        }
        finder(3, 3);
        finder(size - 4, 3);
        finder(3, size - 4);
        if (version > 1)
            for (int dy = -2; dy <= 2; ++dy)
                for (int dx = -2; dx <= 2; ++dx)
                    set(size - 7 + dx, size - 7 + dy, std::max(std::abs(dx), std::abs(dy)) != 1);
        format(0); // reserves its modules
    }
    void fill(const QVector<quint8> &words) {
        qsizetype i = 0;
        for (int right = size - 1; right >= 1; right -= 2) {
            if (right == 6)
                right = 5;
            for (int step = 0; step < size; ++step)
                for (int j = 0; j < 2; ++j) {
                    const int x = right - j, y = ((right + 1) & 2) == 0 ? size - 1 - step : step;
                    if (fixed[y * size + x] || i >= words.size() * 8)
                        continue;
                    dark[y * size + x] = (words[i >> 3] >> (7 - (i & 7))) & 1;
                    ++i;
                }
        }
    }
    void mask(int m) {
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x) {
                bool flip = false;
                switch (m) {
                case 0: flip = (x + y) % 2 == 0; break;
                case 1: flip = y % 2 == 0; break;
                case 2: flip = x % 3 == 0; break;
                case 3: flip = (x + y) % 3 == 0; break;
                case 4: flip = (x / 3 + y / 2) % 2 == 0; break;
                case 5: flip = x * y % 2 + x * y % 3 == 0; break;
                case 6: flip = (x * y % 2 + x * y % 3) % 2 == 0; break;
                case 7: flip = ((x + y) % 2 + x * y % 3) % 2 == 0; break;
                }
                if (flip && !fixed[y * size + x])
                    dark[y * size + x] = !dark[y * size + x];
            }
    }
    // Runs, blocks and balance of dark and light: enough to keep a scanner comfortable.
    int penalty() const {
        int score = 0, count = 0;
        for (int way = 0; way < 2; ++way)
            for (int a = 0; a < size; ++a)
                for (int b = 0, run = 0; b < size; ++b) {
                    const bool on = way ? dark[b * size + a] : dark[a * size + b];
                    const bool same = b && on == (way ? dark[(b - 1) * size + a] : dark[a * size + b - 1]);
                    run = same ? run + 1 : 1;
                    score += run == 5 ? 3 : run > 5 ? 1 : 0;
                }
        for (int y = 0; y + 1 < size; ++y)
            for (int x = 0; x + 1 < size; ++x) {
                const bool on = dark[y * size + x];
                if (on == dark[y * size + x + 1] && on == dark[(y + 1) * size + x] && on == dark[(y + 1) * size + x + 1])
                    score += 3;
            }
        for (bool on : dark)
            count += on;
        return score + std::abs(count * 20 - size * size * 10) / (size * size) * 10;
    }
};
} // namespace

QrCode QrCode::encode(const QByteArray &text) {
    int version = 1;
    while (version <= int(kMedium.size()) && text.size() + 2 > kMedium[size_t(version - 1)].data * kMedium[size_t(version - 1)].blocks)
        ++version;
    if (text.isEmpty() || version > int(kMedium.size()))
        return {};
    Matrix base(17 + 4 * version);
    base.patterns(version);
    base.fill(codewords(text, kMedium[size_t(version - 1)]));
    int best = std::numeric_limits<int>::max();
    QrCode code;
    for (int m = 0; m < 8; ++m) {
        Matrix tried = base;
        tried.mask(m);
        tried.format(m);
        if (const int score = tried.penalty(); score < best) {
            best = score;
            code = {tried.size, tried.dark};
        }
    }
    return code;
}
QImage QrCode::image(int scale) const {
    if (!size)
        return {};
    QImage picture((size + 8) * scale, (size + 8) * scale, QImage::Format_RGB32);
    picture.fill(Qt::white);
    for (int y = 0; y < size * scale; ++y)
        for (int x = 0; x < size * scale; ++x)
            if (dark[y / scale * size + x / scale])
                picture.setPixel(x + 4 * scale, y + 4 * scale, qRgb(0, 0, 0));
    return picture;
}
} // namespace cf
