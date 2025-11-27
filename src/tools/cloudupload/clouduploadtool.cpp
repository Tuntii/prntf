// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-FileCopyrightText: 2024 Flameshot Contributors

#include "clouduploadtool.h"
#include "src/tools/imgupload/storages/tunti35/tunti35uploader.h"
#include <QPainter>

CloudUploadTool::CloudUploadTool(QObject* parent)
  : AbstractActionTool(parent)
{}

bool CloudUploadTool::closeOnButtonPressed() const
{
    return false;  // Don't close immediately, let upload complete
}

QIcon CloudUploadTool::icon(const QColor& background, bool inEditor) const
{
    Q_UNUSED(inEditor)
    return QIcon(iconPath(background) + "cloud-upload.svg");
}

QString CloudUploadTool::name() const
{
    return tr("Cloud Upload");
}

CaptureTool::Type CloudUploadTool::type() const
{
    return CaptureTool::TYPE_CLOUDUPLOAD;
}

QString CloudUploadTool::description() const
{
    return tr("Upload screenshot to prn.tf");
}

CaptureTool* CloudUploadTool::copy(QObject* parent)
{
    return new CloudUploadTool(parent);
}

void CloudUploadTool::pressed(CaptureContext& context)
{
    emit requestAction(REQ_CLEAR_SELECTION);
    
    // Get the screenshot
    QPixmap screenshot = context.selectedScreenshotArea();
    
    // Validate screenshot before creating uploader
    if (screenshot.isNull() || screenshot.width() == 0 || screenshot.height() == 0) {
        // If no selection, use full capture
        screenshot = context.screenshot;
    }
    
    // Create and show the uploader (will be shown asynchronously)
    auto* uploader = new Tunti35Uploader(screenshot);
    uploader->setAttribute(Qt::WA_DeleteOnClose);
    uploader->show();
    
    // Close the capture widget after starting upload
    emit requestAction(REQ_CLOSE_GUI);
}
