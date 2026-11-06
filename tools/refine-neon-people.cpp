// SPDX-License-Identifier: GPL-3.0-or-later
// Offline metadata authoring only. Never writes source images or runtime masks.
#include <QCoreApplication>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QPainter>
#include <QRegularExpression>
#include <QSvgRenderer>
#include <opencv2/core.hpp>
#include <opencv2/imgcodecs.hpp>
#include <opencv2/imgproc.hpp>
#include <iostream>

int main(int argc,char **argv)
{
    QCoreApplication application(argc,argv);
    cv::setNumThreads(2);
    if (argc!=4) { std::cerr<<"Usage: refine-neon-people source.png seed.svg margin-pixels\n"; return 2; }
    const int margin=QString::fromLocal8Bit(argv[3]).toInt();
    if (margin<0 || margin>12) return 2;
    const cv::Mat image=cv::imread(argv[1],cv::IMREAD_COLOR);
    if (image.empty() || image.cols>4096 || image.rows>4096) return 2;
    QSvgRenderer svg(QString::fromLocal8Bit(argv[2]));
    if (!svg.isValid() || svg.viewBox()!=QRect(0,0,image.cols,image.rows)) return 2;
    QImage guide(image.cols,image.rows,QImage::Format_Grayscale8);
    guide.fill(0);
    { QPainter painter(&guide); svg.render(&painter); }
    cv::Mat seed(image.rows,image.cols,CV_8UC1,guide.bits(),guide.bytesPerLine());
    cv::Mat inside,outside,mask(image.size(),CV_8UC1,cv::Scalar(cv::GC_BGD));
    cv::threshold(seed,seed,127,255,cv::THRESH_BINARY);
    const auto kernel=cv::getStructuringElement(cv::MORPH_ELLIPSE,cv::Size(2*margin+1,2*margin+1));
    cv::erode(seed,inside,kernel); cv::dilate(seed,outside,kernel);
    mask.setTo(cv::GC_PR_BGD,outside); mask.setTo(cv::GC_PR_FGD,seed); mask.setTo(cv::GC_FGD,inside);
    if (cv::countNonZero(inside)<10 || cv::countNonZero(outside)==image.rows*image.cols) return 2;
    cv::Mat background,foreground;
    if (margin>0) cv::grabCut(image,mask,cv::Rect(),background,foreground,3,cv::GC_INIT_WITH_MASK);
    cv::Mat selected=(mask==cv::GC_FGD)|(mask==cv::GC_PR_FGD);
    std::vector<std::vector<cv::Point>> contours;
    std::vector<cv::Vec4i> hierarchy;
    cv::findContours(selected,contours,hierarchy,cv::RETR_CCOMP,cv::CHAIN_APPROX_SIMPLE);
    QString path; int points=0,retained=0;
    for (const auto &contour:contours) {
        if (std::abs(cv::contourArea(contour))<6) continue;
        std::vector<cv::Point> simplified;
        cv::approxPolyDP(contour,simplified,.65,true);
        if (simplified.size()<3) continue;
        path+=QStringLiteral("M %1 %2 ").arg(simplified.front().x).arg(simplified.front().y);
        for (size_t i=1;i<simplified.size();++i)
            path+=QStringLiteral("L %1 %2 ").arg(simplified[i].x).arg(simplified[i].y);
        path+=QStringLiteral("Z "); points+=static_cast<int>(simplified.size()); ++retained;
    }
    if (path.isEmpty() || path.size()>32768) return 3;
    const QJsonObject result{{"path",path.trimmed()},{"points",points},{"contours",retained},{"margin",margin}};
    std::cout<<QJsonDocument(result).toJson(QJsonDocument::Compact).constData()<<'\n';
    return 0;
}
