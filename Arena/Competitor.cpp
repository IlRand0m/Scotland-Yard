#include "pch.h"

#include "Competitor.h"

#include <array>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <exception>
#include <filesystem>
#include <fstream>
#include <ios>
#include <istream>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#define WIN32_LEAN_AND_MEAN
#define NOATOM
#define NOGDI
#define NOGDICAPMASKS
#define NOMETAFILE
#define NOMINMAX
#define NOMSG
#define NOOPENFILE
#define NORASTEROPS
#define NOSCROLL
#define NOSOUND
#define NOSYSMETRICS
#define NOTEXTMETRIC
#define NOWH
#define NOCOMM
#define NOKANJI
#define NOCRYPT
#define NOMCX
#define NOIME
#include <Windows.h>
#include <fileapi.h>
#include <handleapi.h>
#include <minwinbase.h>
#include <namedpipeapi.h>
#include <processthreadsapi.h>

#include "CheckedPosition.h"
#include "Move.h"
#include "OmegaException.h"

using namespace std;
using namespace filesystem;
using namespace chrono;


namespace {
	static inline constexpr DWORD BufferSize = 1024;
	std::atomic_uint32_t uuid{ 0 };

	path get_log_path(const path& eng, std::uint32_t id) {
		path logPath = "./logs";
		if (!exists(logPath)) {
			if (!create_directory(logPath)) {
				throw std::exception{};
			}
		}
		logPath /= std::to_string(id);
		logPath += ' ';
		logPath += eng.stem();
		logPath.replace_extension("log");
		return logPath;
	}
}


class Competitor::CompetitorImpl {
public:
	explicit CompetitorImpl(const path& engine);
	~CompetitorImpl() noexcept;

	void uci_new_game();
	void position(const CheckedPosition& pos, const std::vector<Move>& moves);
	Move go(std::chrono::milliseconds time);

private:
	void create_pipes(HANDLE& childInRead, HANDLE& childOutWrite);
	void create_child_process(const path& engine, HANDLE& childInRead, HANDLE& childOutWrite);
	void write(string_view cmd);
	string read();
	void send_await_basic(string_view cmd, string_view reply);
	string send_await(string_view cmd, string_view replyStart);

	HANDLE childInWrite = nullptr;
	HANDLE childOutRead = nullptr;

	PROCESS_INFORMATION piProcInfo = {};

	string reportedName;

	string buffer{};
	char* bufferBegin = buffer.data();
	char* bufferEnd = buffer.data();

	std::uint32_t id = uuid.fetch_add(1, std::memory_order::acq_rel);
	std::ofstream log;
};


Competitor::Competitor(const path& engine) : impl{ std::make_unique<CompetitorImpl>(engine) } {}

Competitor::~Competitor() noexcept = default;

void Competitor::uci_new_game() {
	impl->uci_new_game();
}

void Competitor::position(const CheckedPosition& pos, const std::vector<Move>& moves) {
	impl->position(pos, moves);
}

Move Competitor::go(std::chrono::milliseconds time) {
	return impl->go(time);
}

Competitor::CompetitorImpl::CompetitorImpl(const path& engine) : log{ get_log_path(engine, id) } {
	{
		HANDLE childInRead = nullptr;
		HANDLE childOutWrite = nullptr;
		create_pipes(childInRead, childOutWrite);
		create_child_process(engine, childInRead, childOutWrite);
	}
	{
		array<char, BufferSize> replyBuffer{};
		DWORD charsRead{ 0 };
		__assume(childOutRead != nullptr);
		if (!ReadFile(childOutRead, replyBuffer.data(), static_cast<DWORD>(replyBuffer.size()), &charsRead, nullptr)) {
			throw std::exception{};
		}
		string_view replyView{ replyBuffer.data(), replyBuffer.data() + charsRead };
		reportedName.assign(replyView.data(), replyView.find_first_of("\r\n"));
	}
	send_await_basic("uci\n", "uciok");
	send_await_basic("isready\n", "readyok");
}

Competitor::CompetitorImpl::~CompetitorImpl() noexcept {
	try {
		write("quit\n");
		CloseHandle(piProcInfo.hProcess);
		CloseHandle(piProcInfo.hThread);
		CloseHandle(childInWrite);
		CloseHandle(childOutRead);
	} catch (...) {}
}

void Competitor::CompetitorImpl::uci_new_game() {
	write("ucinewgame\n");
}

void Competitor::CompetitorImpl::position(const CheckedPosition& pos, const std::vector<Move>& moves) {
	stringstream ss{};

	ss << "position "
		<< pos;

	if (!moves.empty()) {
		ss << " moves";
		for (const Move& m : moves) {
			ss << ' ' << m;
		}
	}

	ss << '\n';

	string str{ ss.str() };

	write(str);
}

Move Competitor::CompetitorImpl::go(milliseconds time) {
	stringstream ss{};
	ss << "go time " << time.count() << std::endl;
	//std::ignore = time;
	//ss << "go depth 5\n";
	string cmd{ ss.str() };
	string reply{ send_await(cmd, "bestmove") };
	stringstream replyStream{ reply };
	string bestmove{};
	replyStream >> std::skipws >> bestmove;
	Move move{};
	replyStream >> std::skipws >> move;
	return move;
}

void Competitor::CompetitorImpl::create_pipes(HANDLE& childInRead, HANDLE& childOutWrite) {
	SECURITY_ATTRIBUTES saAttr{};

	saAttr.nLength = sizeof(saAttr);
	saAttr.bInheritHandle = true;
	saAttr.lpSecurityDescriptor = nullptr;

	if (!CreatePipe(&childOutRead, &childOutWrite, &saAttr, 0)) {
		throw std::exception{};
	}

	if (!SetHandleInformation(childOutRead, HANDLE_FLAG_INHERIT, 0)) {
		throw std::exception{};
	}

	if (!CreatePipe(&childInRead, &childInWrite, &saAttr, 0)) {
		throw std::exception{};
	}

	if (!SetHandleInformation(childInWrite, HANDLE_FLAG_INHERIT, 0)) {
		throw std::exception{};
	}
}

void Competitor::CompetitorImpl::create_child_process(const path& engine, HANDLE& childInRead, HANDLE& childOutWrite) {
	const wstring enginePath{ engine.wstring() };

	STARTUPINFO siStartInfo{};
	siStartInfo.cb = sizeof(siStartInfo);
	siStartInfo.hStdError = childOutWrite;
	siStartInfo.hStdOutput = childOutWrite;
	siStartInfo.hStdInput = childInRead;
	siStartInfo.dwFlags |= STARTF_USESTDHANDLES;

	if (!CreateProcess(enginePath.c_str(), nullptr, nullptr, nullptr, true, 0/*CREATE_NEW_CONSOLE*/, nullptr, nullptr, &siStartInfo, &piProcInfo)) {
		throw std::exception{};
	}

	if (!CloseHandle(childOutWrite)) {
		throw std::exception{};
	}

	if (!CloseHandle(childInRead)) {
		throw std::exception{};
	}
}

//writes a \n delimited command to the process
void Competitor::CompetitorImpl::write(string_view cmd) {
	if (!cmd.ends_with('\n')) {
		throw std::exception{};
	}

	log << cmd << std::flush;

	for (DWORD allwritten{ 0 }, written{ 0 }; allwritten != cmd.size(); allwritten += written) {
		if (!WriteFile(childInWrite, cmd.data() + allwritten, static_cast<DWORD>(cmd.size() - allwritten), &written, nullptr)) {
			throw std::exception{};
		}
	}
}

//reads a line from the process, skips \r\n at the end
string Competitor::CompetitorImpl::read() try {
	string result{};
	do {
		if (bufferBegin == bufferEnd) {
			buffer.resize(BufferSize);
			DWORD readChars{ 0 };
			if (not ReadFile(childOutRead, buffer.data(), static_cast<DWORD>(buffer.size()), &readChars, nullptr)) {
				do {
					const DWORD lastError{ GetLastError() };
					if (lastError != ERROR_MORE_DATA) {
						throw OmegaException{ "ReadFile gave error different from ERROR_MORE_DATA, was "s, lastError };
					}
					buffer.resize(buffer.size() * 2);
				} while (not ReadFile(childOutRead, buffer.data(), static_cast<DWORD>(buffer.size()), &readChars, nullptr));
			}
			bufferBegin = buffer.data();
			bufferEnd = bufferBegin + readChars;
			if (readChars > 0) {
				std::string bufString{ bufferBegin, bufferEnd };
				std::size_t offset{ 0 };
				while ((offset = bufString.find('\r')) != std::string::npos) {
					bufString.erase(offset, 1);
				}
				log << bufString << std::flush;
			}
		}
		string_view bufferView{ bufferBegin, bufferEnd };
		size_t lineEnd{ bufferView.find_first_of("\r\n") };
		if (lineEnd == string_view::npos) {
			result.append(bufferView);
			bufferBegin = bufferEnd;
		} else {
			result.append(bufferView, 0, lineEnd);
			bufferBegin += lineEnd;
			bufferView.remove_prefix(lineEnd);
			size_t nextLine = bufferView.find_first_not_of("\r\n");
			bufferBegin = nextLine == string_view::npos ? bufferEnd : (bufferBegin + nextLine);
			return result;
		}
	} while (true);
} catch (const std::exception& exc) {
	std::cout << reportedName << '\t' << exc.what() << '\n';
	log << exc.what() << '\n';
	throw;
}

void Competitor::CompetitorImpl::send_await_basic(string_view cmd, string_view reply) {
	write(cmd);

	do {
		if (read() == reply) {
			return;
		}
	} while (true);
}

string Competitor::CompetitorImpl::send_await(string_view cmd, string_view replyStart) {
	write(cmd);

	do {
		if (string rep{ read() }; rep.starts_with(replyStart)) {
			return rep;
		}
	} while (true);
}
