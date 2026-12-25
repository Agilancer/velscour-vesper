// stands in for SuperTuxKart's src/online/http_request_curl.cpp: every request fails at once
#include "online/http_request.hpp"
bool Online::globalHTTPRequestInit() { return true; }
void Online::globalHTTPRequestCleanup() {}
void Online::HTTPRequest::operation() { m_result_code = 7; }
const char *Online::HTTPRequest::getDownloadErrorMessage() const { return "no network"; }
