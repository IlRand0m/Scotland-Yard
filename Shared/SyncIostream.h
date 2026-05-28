#pragma once
#include <iosfwd>
#include <iostream>
#include <mutex>


class sync_ostream;
class bulk_sync_ostream;

class sync_ostream_temporary {
public:
	sync_ostream_temporary(sync_ostream* sos);
	sync_ostream_temporary(const sync_ostream_temporary&) = delete;
	sync_ostream_temporary(sync_ostream_temporary&& o) noexcept;
	sync_ostream_temporary& operator=(const sync_ostream_temporary&) = delete;
	sync_ostream_temporary& operator=(sync_ostream_temporary&& o) noexcept;
	~sync_ostream_temporary() noexcept;

	template <class T>
	sync_ostream_temporary&& operator<<(const T& o) &&;
	sync_ostream_temporary&& operator<<(const char* str) &&;
	sync_ostream_temporary&& operator<<(std::streambuf* buf) &&;

	sync_ostream_temporary&& operator<<(std::ostream& (__cdecl* manip)(std::ostream&));

private:
	sync_ostream* m_ostream;
};

class sync_ostream {
public:
	friend class sync_ostream_temporary;
	friend class bulk_sync_ostream;

	sync_ostream(std::ostream& os) noexcept;

	bulk_sync_ostream bulk();

	template <class T>
	sync_ostream_temporary operator<<(const T& o);
	sync_ostream_temporary operator<<(const char* str);
	sync_ostream_temporary operator<<(std::stringbuf* buf);

private:
	std::ostream& m_stream;
	std::mutex m_mutex;
};

class bulk_sync_ostream {
public:
	bulk_sync_ostream(sync_ostream& os) noexcept;
	~bulk_sync_ostream() noexcept;

	template <class T>
	std::ostream& operator<<(const T& o);
	std::ostream& operator<<(const char* str);
	std::ostream& operator<<(std::stringbuf* buf);

private:
	sync_ostream& m_ostream;
};

/// @brief object used as std::cout, but synchronized using a mutex
extern sync_ostream sync_cout;

template <class T>
sync_ostream_temporary&& sync_ostream_temporary::operator<<(const T& o) && {
	m_ostream->m_stream << o;
	return std::move(*this);
}

template <class T>
sync_ostream_temporary sync_ostream::operator<<(const T& o) {
	return sync_ostream_temporary{ this } << o;
}

template <class T>
std::ostream& bulk_sync_ostream::operator<<(const T& o) {
	return m_ostream.m_stream << o;
}
