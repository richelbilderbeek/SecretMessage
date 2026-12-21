// Tests all classes and dialogs, used to measure the code coverage
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <iostream>
#include <string>
#include <vector>

#include <boost/shared_ptr.hpp>

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTimer>

#include "qtsecretmessagecreatedialog.h"
#include "qtsecretmessageextractdialog.h"
#include "qtsecretmessagemenudialog.h"
#include "secretmessagemaindialog.h"
#include "secretmessagemenudialog.h"

namespace {

int n_errors = 0;

void check(const bool condition, const std::string& description)
{
  if (!condition)
  {
    std::cerr << "Test failed: " << description << '\n';
    ++n_errors;
  }
}

const std::string source_filename = "secretmessage_test_source.png";
const std::string message_filename = "secretmessage_test_message.png";
const std::string result_filename = "secretmessage_test_result.png";

/// A white image with a single pure red pixel
QImage create_source()
{
  QImage image(4, 4, QImage::Format_RGB32);
  image.fill(qRgb(255, 255, 255));
  image.setPixel(1, 1, qRgb(255, 0, 0));
  image.setPixel(2, 2, qRgb(13, 13, 13));
  return image;
}

/// A white image with a black pixel as the message
QImage create_message()
{
  QImage image(4, 4, QImage::Format_RGB32);
  image.fill(qRgb(255, 255, 255));
  image.setPixel(0, 0, qRgb(0, 0, 0));
  return image;
}

void test_main_dialog()
{
  const ribi::sema::MainDialog d;
  const boost::shared_ptr<const QImage> source(new QImage(create_source()));
  const boost::shared_ptr<const QImage> message(new QImage(create_message()));
  const boost::shared_ptr<const QImage> result = d.CreateSecretMessageRed(source, message);
  check(*result != *source, "Hiding a message changes the image");
  const boost::shared_ptr<const QImage> extracted = d.ExtractMessageRed(result);
  check(!d.IsWhite(extracted->pixel(0, 0)), "The message pixel is extracted");
  check(d.IsWhite(extracted->pixel(1, 1)), "The other pixels are not part of the message");
  check(d.IsWhite(qRgb(255, 255, 255)), "White is white");
  check(!d.IsWhite(qRgb(0, 0, 0)), "Black is not white");
}

void test_menu_dialog()
{
  ribi::sema::MenuDialog d;
  for (const std::string arg: {"--about", "--help", "--history", "--licence", "--version"})
  {
    check(d.Execute( {"SecretMessage", arg} ) == 0, "Command-line argument " + arg);
  }
  create_source().save(source_filename.c_str());
  create_message().save(message_filename.c_str());
  std::remove(result_filename.c_str());
  check(d.Execute( {"SecretMessage"} ) == 1, "Without arguments, show the help");
  check(d.Execute( {"SecretMessage", "-s", "absent.png", "-m", message_filename, "-r", result_filename} ) == 1, "Absent source");
  check(d.Execute( {"SecretMessage", "-s", source_filename, "-m", "absent.png", "-r", result_filename} ) == 1, "Absent message");
  check(d.Execute( {"SecretMessage", "--source", source_filename, "--message", message_filename, "--result", result_filename} ) == 0, "Create a secret message");
  check(QFile::exists(result_filename.c_str()), "The result is saved");
  check(d.Execute( {"SecretMessage", "-s", source_filename, "-m", message_filename, "-r", result_filename} ) == 1, "Do not overwrite");
  check(d.Execute( {"SecretMessage", "-s", source_filename, "-m", message_filename, "-r", result_filename, "--force"} ) == 0, "Force overwrite");
}

/// The filenames to select in the next file dialogs.
/// An empty filename cancels the file dialog
std::deque<std::string> filenames_to_select;

/// Handle every modal dialog regularly, so that a modal dialog does not block the test:
/// a file dialog selects the next filename, any other dialog is closed
void handle_modal_dialogs_regularly()
{
  QTimer * const timer = new QTimer(qApp);
  QObject::connect(timer, &QTimer::timeout, []()
    {
      QWidget * const w = QApplication::activeModalWidget();
      if (!w) return;
      QFileDialog * const file_dialog = qobject_cast<QFileDialog*>(w);
      if (file_dialog && !filenames_to_select.empty() && !filenames_to_select.front().empty())
      {
        // Type the filename, as a file dialog may not have read its folder yet
        file_dialog->findChild<QLineEdit*>("fileNameEdit")->setText(
          QDir::current().absoluteFilePath(filenames_to_select.front().c_str())
        );
        filenames_to_select.pop_front();
        static_cast<QDialog*>(file_dialog)->accept();
        return;
      }
      if (file_dialog && !filenames_to_select.empty()) filenames_to_select.pop_front();
      w->close();
    }
  );
  timer->start(100);
}

void test_qt_create_dialog()
{
  ribi::sema::QtSecretMessageCreateDialog d;
  d.show();
  // Cancel all file dialogs
  filenames_to_select = { "", "", "" };
  d.findChild<QPushButton*>("button_load_original")->click();
  d.findChild<QPushButton*>("button_load_secret")->click();
  d.findChild<QPushButton*>("button_save")->click();
  check(filenames_to_select.empty(), "All file dialogs are shown");
  // Select files
  std::remove(result_filename.c_str());
  filenames_to_select = { source_filename, message_filename, result_filename };
  d.findChild<QPushButton*>("button_load_original")->click();
  d.findChild<QPushButton*>("button_load_secret")->click();
  check(d.findChild<QLabel*>("label_result")->pixmap() != nullptr, "The result is shown");
  d.findChild<QPushButton*>("button_save")->click();
  check(QFile::exists(result_filename.c_str()), "The result is saved");
}

void test_qt_extract_dialog()
{
  ribi::sema::QtExtractDialog d;
  d.show();
  filenames_to_select = { "" };
  d.findChild<QPushButton*>("button_load")->click();
  filenames_to_select = { result_filename };
  d.findChild<QPushButton*>("button_load")->click();
  check(d.findChild<QLabel*>("label_result")->pixmap() != nullptr, "The extracted message is shown");
}

void test_qt_menu_dialog()
{
  ribi::sema::QtMenuDialog d;
  d.show();
  d.findChild<QPushButton*>("button_about")->click();
  d.findChild<QPushButton*>("button_create")->click();
  d.findChild<QPushButton*>("button_extract")->click();
  check(d.isVisible(), "The menu is shown");
  d.findChild<QPushButton*>("button_quit")->click();
  check(!d.isVisible(), "Quit closes the menu");
}

} //~namespace

int main(int argc, char * argv[])
{
  test_main_dialog();
  test_menu_dialog();

  QApplication app(argc, argv);
  handle_modal_dialogs_regularly();
  test_qt_create_dialog();
  test_qt_extract_dialog();
  test_qt_menu_dialog();

  for (const std::string& filename: {source_filename, message_filename, result_filename})
  {
    std::remove(filename.c_str());
  }

  if (n_errors != 0)
  {
    std::cerr << n_errors << " test(s) failed\n";
    return EXIT_FAILURE;
  }
  std::cout << "All tests passed\n";
  return EXIT_SUCCESS;
}
