#include "WinUpdateChecker.h"
#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QThread>
#include <windows.h>
#include <winhttp.h>

namespace {
constexpr wchar_t kHost[] = L"api.github.com";
constexpr wchar_t kPath[] = L"/repos/Layellie/EyeHealth/releases/latest";
constexpr int kTimeoutMs = 4000;
constexpr qsizetype kMaxResponse = 512 * 1024;

struct InternetCloser {
    using pointer = HINTERNET;
    void operator()(HINTERNET h) const { WinHttpCloseHandle(h); }
};
using InternetHandle = std::unique_ptr<void, InternetCloser>;

QByteArray download() {
    const InternetHandle session(WinHttpOpen(L"EyeHealth", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                                             WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0));
    if (!session) return {};
    WinHttpSetTimeouts(session.get(), kTimeoutMs, kTimeoutMs, kTimeoutMs, kTimeoutMs);
    const InternetHandle connection(WinHttpConnect(session.get(), kHost, INTERNET_DEFAULT_HTTPS_PORT, 0));
    if (!connection) return {};
    const InternetHandle request(WinHttpOpenRequest(connection.get(), L"GET", kPath, nullptr, WINHTTP_NO_REFERER,
                                                    WINHTTP_DEFAULT_ACCEPT_TYPES, WINHTTP_FLAG_SECURE));
    if (!request) return {};
    if (!WinHttpSendRequest(request.get(), WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
        || !WinHttpReceiveResponse(request.get(), nullptr))
        return {};

    DWORD status = 0;
    DWORD size = sizeof(status);
    if (!WinHttpQueryHeaders(request.get(), WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                             WINHTTP_HEADER_NAME_BY_INDEX, &status, &size, WINHTTP_NO_HEADER_INDEX)
        || status != HTTP_STATUS_OK)
        return {};

    QByteArray body;
    char buffer[8192];
    DWORD read = 0;
    while (WinHttpReadData(request.get(), buffer, sizeof(buffer), &read)) {
        if (read == 0) return body;
        body.append(buffer, static_cast<qsizetype>(read));
        if (body.size() > kMaxResponse) return {};
    }
    return {};
}
}

WinUpdateChecker::WinUpdateChecker(QObject *parent) : QObject(parent) {}

WinUpdateChecker::~WinUpdateChecker() {
    if (m_thread) m_thread->wait(); // bounded by the request timeouts
}

void WinUpdateChecker::check() {
    if (m_thread && m_thread->isRunning()) return;
    if (m_thread) m_thread->wait();
    m_thread.reset(QThread::create([this] {
        const QString tag = QJsonDocument::fromJson(download()).object().value(QLatin1String("tag_name")).toString();
        emit finished(tag); // queued to the receiver's thread
    }));
    m_thread->start();
}
