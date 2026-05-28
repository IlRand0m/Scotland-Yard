#include "pch.h"

#include "SyncIostream.h"

#include <iosfwd>
#include <iostream>
#include <sstream>

#include "Exceptions.h"


sync_ostream sync_cout{ std::cout };


sync_ostream_temporary::sync_ostream_temporary(sync_ostream* sos) : m_ostream{ sos } {
	if (sos == nullptr) {
		Exceptions::logic_error();
	}
	m_ostream->m_mutex.lock();
}

sync_ostream_temporary::sync_ostream_temporary(sync_ostream_temporary&& o) noexcept : m_ostream{ o.m_ostream } {
	o.m_ostream = nullptr;
}

sync_ostream_temporary& sync_ostream_temporary::operator=(sync_ostream_temporary&& o) noexcept {
	if (this != &o) {
		m_ostream = o.m_ostream;
		o.m_ostream = nullptr;
	}
	return *this;
}

sync_ostream_temporary::~sync_ostream_temporary() noexcept {
	if (m_ostream != nullptr) {
		m_ostream->m_mutex.unlock();
	}
}

sync_ostream_temporary&& sync_ostream_temporary::operator<<(const char* str) && {
	m_ostream->m_stream << str;
	return std::move(*this);
}

sync_ostream_temporary&& sync_ostream_temporary::operator<<(std::streambuf* buf) && {
	m_ostream->m_stream << buf;
	return std::move(*this);
}

sync_ostream_temporary&& sync_ostream_temporary::operator<<(std::ostream& (__cdecl* manip)(std::ostream&)) {
	m_ostream->m_stream << manip;
	return std::move(*this);
}

sync_ostream::sync_ostream(std::ostream& os) noexcept : m_stream{ os } {}

bulk_sync_ostream sync_ostream::bulk() {
	return { *this };
}

sync_ostream_temporary sync_ostream::operator<<(const char* str) {
	return sync_ostream_temporary{ this } << str;
}

sync_ostream_temporary sync_ostream::operator<<(std::stringbuf* buf) {
	return sync_ostream_temporary{ this } << static_cast<std::streambuf*>(buf);
}

bulk_sync_ostream::bulk_sync_ostream(sync_ostream& os) noexcept : m_ostream{ os } {
	m_ostream.m_mutex.lock();
}

bulk_sync_ostream::~bulk_sync_ostream() noexcept {
	m_ostream.m_mutex.unlock();
}

std::ostream& bulk_sync_ostream::operator<<(const char* str) {
	return m_ostream.m_stream << str;
}

std::ostream& bulk_sync_ostream::operator<<(std::stringbuf* buf) {
	return m_ostream.m_stream << buf;
}
