#pragma once
#include <QObject>
#include <memory>

class QThread;

// Asks GitHub for the newest release tag. WinHTTP keeps Qt's TLS plugins out of the package.
class WinUpdateChecker : public QObject {
    Q_OBJECT
public:
    explicit WinUpdateChecker(QObject *parent = nullptr);
    ~WinUpdateChecker() override;

    void check(); // does nothing while a check is running

signals:
    void finished(const QString &tag); // empty when the check failed

private:
    std::unique_ptr<QThread> m_thread;
};
