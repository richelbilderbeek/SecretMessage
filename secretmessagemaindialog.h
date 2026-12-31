#ifndef SECRETMESSAGEMAINDIALOG_H
#define SECRETMESSAGEMAINDIALOG_H

class QImage;
typedef unsigned int QRgb;

namespace ribi {
namespace sema {

struct MainDialog
{
  MainDialog();

  QImage CreateSecretMessageRed(
    const QImage& plain,
    const QImage& secret
  ) const noexcept;

  QImage ExtractMessageRed(
    const QImage& secret
  ) const noexcept;

  bool IsWhite(const QRgb& rgb) const noexcept;


  private:
};

void TestMainDialog() noexcept;

} //~namespace sema
} //~namespace ribi

#endif // SECRETMESSAGEMAINDIALOG_H
