#pragma once
#include "ExportOptions.h"
#include "editor/EditProject.h"
#include <QSize>
#include <QStringList>
namespace cf {
// FFmpeg command line that renders a montage.
QStringList exportArguments(const EditProject &, const QString &destination, const ExportOptions &);
// Size of the rendered picture; the texts are drawn for it.
QSize exportSize(const EditProject &, const ExportOptions &);
} // namespace cf
