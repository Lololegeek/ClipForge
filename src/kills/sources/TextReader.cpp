#include "TextReader.h"
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Globalization.h>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Media.Ocr.h>
#include <winrt/Windows.Storage.Streams.h>
#include <algorithm>
#include <cstring>
namespace cf {
using namespace winrt::Windows::Graphics::Imaging;
using winrt::Windows::Media::Ocr::OcrEngine;
struct TextReader::Engine {
    OcrEngine ocr{nullptr};
};
TextReader::TextReader() : engine_(std::make_unique<Engine>()) {
    try {
        engine_->ocr = OcrEngine::TryCreateFromUserProfileLanguages();
        if (!engine_->ocr)
            for (const auto &language : OcrEngine::AvailableRecognizerLanguages())
                if (!engine_->ocr)
                    engine_->ocr = OcrEngine::TryCreateFromLanguage(language);
    } catch (const winrt::hresult_error &e) {
        qWarning().noquote() << "Text recognition unavailable:" << QString::fromWCharArray(e.message().c_str());
    }
}
TextReader::~TextReader() = default;
bool TextReader::available() const {
    return engine_->ocr != nullptr;
}
QList<TextWord> TextReader::read(const QImage &image, double scale) {
    if (!available() || image.isNull())
        return {};
    const double limit = double(OcrEngine::MaxImageDimension()) / std::max(image.width(), image.height());
    scale = std::min(scale, limit);
    const QImage picture = (scale == 1 ? image : image.scaled(image.size() * scale, Qt::IgnoreAspectRatio, Qt::SmoothTransformation))
                               .convertToFormat(QImage::Format_RGB32);
    QList<TextWord> words;
    try {
        const auto row = uint32_t(picture.width()) * 4;
        winrt::Windows::Storage::Streams::Buffer pixels(row * uint32_t(picture.height()));
        pixels.Length(pixels.Capacity());
        for (int y = 0; y < picture.height(); ++y)
            std::memcpy(pixels.data() + size_t(row) * y, picture.constScanLine(y), row);
        const auto bitmap = SoftwareBitmap::CreateCopyFromBuffer(pixels, BitmapPixelFormat::Bgra8, picture.width(), picture.height(), BitmapAlphaMode::Ignore);
        const auto result = engine_->ocr.RecognizeAsync(bitmap).get();
        for (const auto &line : result.Lines())
            for (const auto &word : line.Words()) {
                const auto box = word.BoundingRect();
                words << TextWord{QString::fromWCharArray(word.Text().c_str()),
                                  QRectF(box.X / scale, box.Y / scale, box.Width / scale, box.Height / scale)};
            }
    } catch (const winrt::hresult_error &e) {
        qWarning().noquote() << "Text recognition failed:" << QString::fromWCharArray(e.message().c_str());
    }
    return words;
}
} // namespace cf
