// SPDX-License-Identifier: GPL-3.0-or-later

#include <QCoreApplication>
#include <QTimer>

int main(int argc, char *argv[])
{
    QCoreApplication application(argc, argv);
    bool valid = false;
    const int configured = qEnvironmentVariableIntValue(
        "QINDAQT_TEST_PLAIN_CHILD_MILLISECONDS", &valid);
    const int lifetime = valid && configured >= 0 ? configured : 20;
    // Tests that model a crash or a failing helper ask for a non-zero status;
    // the default stays a clean exit.
    bool codeValid = false;
    const int exitCode = qEnvironmentVariableIntValue("QINDAQT_TEST_PLAIN_CHILD_EXIT_CODE", &codeValid);
    QTimer::singleShot(lifetime, &application,
                       [&application, status = codeValid ? exitCode : 0] { application.exit(status); });
    return application.exec();
}
