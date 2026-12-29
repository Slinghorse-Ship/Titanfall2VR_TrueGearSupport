#pragma once
namespace logging {
bool Open();
bool Close();
void Info(const char*, ...);
void Warn(const char*, ...);
}
