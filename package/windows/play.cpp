// play.exe: starts GTA: Liberty City Stories. The first time it makes the game's files from the image (.iso or .chd) of the player's
// PlayStation 2 disc: one in this folder, or one that the player chooses. The same as package/play.sh does on Linux.
// Settings: saves\settings.txt. The log of the last start: log.txt
#include <windows.h>
#include <commdlg.h>
#include <shlobj.h>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;
static const wchar_t TITLE[] = L"GTA: Liberty City Stories", ID[] = L"SLUS_214.23";
static const char ID8[] = "SLUS_214.23";
constexpr uint64_t FILES_MB = 1810, ROOM_MB = 1900;	// what the import writes, and what has to be free
static const wchar_t GAME[] = L"reLCS", ISSUES[] = L"https://github.com/Polarrrris/reLCS/issues";
static fs::path gFolder;

static int say(const std::wstring &s, UINT icon) { return MessageBoxW(nullptr, s.c_str(), TITLE, icon | MB_SETFOREGROUND); }

static std::wstring
lastLines(const fs::path &p, size_t bytes)
{
	std::ifstream f(p, std::ios::binary);
	std::string s((std::istreambuf_iterator<char>(f)), {});
	if(s.size() > bytes) s.erase(0, s.size() - bytes);
	std::wstring w(s.size(), 0);
	w.resize(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size()));
	return w;
}

// Starts a program of this folder without a console; what it prints goes to a file, behind the first line
static HANDLE
start(const std::wstring &program, const std::vector<std::wstring> &arguments, const wchar_t *log, const std::string &first = "")
{
	SECURITY_ATTRIBUTES inherit = { sizeof(inherit), nullptr, TRUE };
	HANDLE out = CreateFileW((gFolder / log).c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, 0, nullptr);
	DWORD done;
	if(!first.empty()) WriteFile(out, first.data(), (DWORD)first.size(), &done, nullptr);
	std::wstring line = L"\"" + (gFolder / program).wstring() + L"\"";
	for(const std::wstring &a : arguments) line += L" \"" + a + L"\"";	// no quotation marks in names, no \ at the end
	STARTUPINFOW s = { sizeof(s) };
	s.dwFlags = STARTF_USESTDHANDLES;
	s.hStdOutput = s.hStdError = out;
	PROCESS_INFORMATION p = {};
	const BOOL good = CreateProcessW((gFolder / program).c_str(), line.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW, nullptr, gFolder.c_str(), &s, &p);
	CloseHandle(out);
	if(!good) return nullptr;
	CloseHandle(p.hThread);
	return p.hProcess;
}
static DWORD
wait(HANDLE process)
{
	DWORD code = 1;
	if(process == nullptr) return code;
	WaitForSingleObject(process, INFINITE);
	GetExitCodeProcess(process, &code);
	CloseHandle(process);
	return code;
}

static bool
isOurDisc(const fs::path &image)
{
	if(wait(start(L"ps2disc.exe", { L"id", image.wstring() }, L"import.txt")) != 0) return false;
	std::ifstream f(gFolder / L"import.txt");
	std::string id;
	std::getline(f, id);
	return id.compare(0, sizeof(ID8) - 1, ID8) == 0;
}
static bool
isImage(const fs::path &p)
{
	return _wcsicmp(p.extension().c_str(), L".iso") == 0 || _wcsicmp(p.extension().c_str(), L".chd") == 0;
}

static fs::path
findImage()	// any name will do: the disc says itself which one it is
{
	std::error_code e;
	for(auto &f : fs::directory_iterator(gFolder, e))
		if(f.is_regular_file(e) && isImage(f.path()) && isOurDisc(f.path())) return f.path();
	while(true){
		wchar_t name[4096] = L"";
		OPENFILENAMEW o = { sizeof(o) };
		o.lpstrFilter = L"PlayStation 2 disc (*.iso, *.chd)\0*.iso;*.chd\0";
		o.lpstrTitle = L"Choose the image of your GTA: Liberty City Stories disc (American PS2 version, SLUS-21423)";
		o.lpstrFile = name;
		o.nMaxFile = 4096;
		o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR | OFN_EXPLORER;
		if(!GetOpenFileNameW(&o)) return {};
		if(isOurDisc(name)) return name;
		say(L"This isn't the American PlayStation 2 disc of the game (SLUS-21423), or the file is incomplete:\n\n" + std::wstring(name) + L"\n\n" + lastLines(gFolder / L"import.txt", 300), MB_ICONWARNING);
	}
}

static bool
import()
{
	std::error_code e;
	const fs::path to = gFolder / L"unfinished";
	fs::remove_all(to, e);	// an import that was interrupted
	const fs::path image = findImage();
	if(image.empty()) return false;
	const fs::space_info room = fs::space(gFolder, e);
	if(!e && room.available < ROOM_MB << 20){
		say(L"Not enough free space. The game needs 1.9 GB on the drive of this folder:\n\n" + gFolder.wstring(), MB_ICONWARNING);
		return false;
	}
	IProgressDialog *dialog = nullptr;
	CoCreateInstance(CLSID_ProgressDialog, nullptr, CLSCTX_INPROC_SERVER, IID_IProgressDialog, (void**)&dialog);
	if(dialog){
		dialog->SetTitle(TITLE);
		dialog->SetLine(1, L"Preparing the game from your disc. This is done once.", FALSE, nullptr);
		dialog->SetLine(2, image.c_str(), TRUE, nullptr);
		dialog->StartProgressDialog(nullptr, nullptr, PROGDLG_NORMAL | PROGDLG_AUTOTIME | PROGDLG_NOMINIMIZE, nullptr);
	}
	HANDLE process = start(L"ps2disc.exe", { L"files", image.wstring(), to.wstring(), L"MOVIES" }, L"import.txt");	// the movies aren't played
	bool cancelled = false;
	while(process && WaitForSingleObject(process, 300) == WAIT_TIMEOUT){
		uint64_t made = 0;
		for(fs::recursive_directory_iterator i(to, e), end; !e && i != end; i.increment(e)){
			std::error_code e2;
			if(i->is_regular_file(e2)) made += i->file_size(e2);
		}
		e.clear();
		if(!dialog) continue;
		dialog->SetProgress64(std::min(made >> 20, FILES_MB), FILES_MB);
		if(dialog->HasUserCancelled() && !cancelled){
			cancelled = true;
			TerminateProcess(process, 1);
		}
	}
	bool good = wait(process) == 0;
	if(good && !cancelled) good = wait(start(L"ps2disc.exe", { L"put", to.wstring(), (gFolder / L"data").wstring(), L"DATA" }, L"import.txt")) == 0;
	if(dialog){
		dialog->StopProgressDialog();
		dialog->Release();
	}
	if(good && !cancelled){
		say(L"The game is ready. The disc image isn't needed any more, you can delete it.", MB_ICONINFORMATION);
		return true;
	}
	fs::remove_all(to, e);
	if(!cancelled) say(L"The game's files could not be made:\n\n" + lastLines(gFolder / L"import.txt", 500), MB_ICONERROR);
	return false;
}

static std::string
lineOf(const wchar_t *file)
{
	std::ifstream f(gFolder / file);
	std::string line;
	std::getline(f, line);
	while(!line.empty() && line.back() == '\r') line.pop_back();
	return line;
}

static std::string
systemName()	// "Windows 11 (10.0.26100)". GetVersionEx doesn't tell the truth to every program
{
	const HMODULE nt = GetModuleHandleW(L"ntdll.dll");
	OSVERSIONINFOW v = { sizeof(v) };
	if(auto get = (LONG (WINAPI*)(OSVERSIONINFOW*))GetProcAddress(nt, "RtlGetVersion")) get(&v);
	std::string s = std::string("Windows ") + (v.dwMajorVersion == 10 ? v.dwBuildNumber >= 22000 ? "11 " : "10 " : "") + "(" + std::to_string(v.dwMajorVersion) + "." + std::to_string(v.dwMinorVersion) + "." + std::to_string(v.dwBuildNumber) + ")";
	if(auto wine = (const char *(*)())GetProcAddress(nt, "wine_get_version")) s += std::string(", Wine ") + wine();
	return s;
}

static std::wstring
encode(const std::string &s)	// for an address on the web. Only ASCII: half a letter at the end of a line would make the address invalid
{
	std::wstring o;
	for(unsigned char c : s){
		if(c >= 128) c = '?';
		if((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '.' || c == '-' || c == '_' || c == '~') o += (wchar_t)c;
		else{ o += L'%'; o += L"0123456789ABCDEF"[c >> 4]; o += L"0123456789ABCDEF"[c & 15]; }
	}
	return o;
}

static std::wstring
wide(const std::string &s)
{
	std::wstring w(s.size(), 0);
	w.resize(MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), (int)w.size()));
	return w;
}

// The game has ended with an error. Says so, and opens a report on GitHub if the player wants to
static void
stopped(bool atStart, const std::string &version, const std::string &system)
{
	std::string why, gpu, last[3];	// last: what was printed before the crash
	{
		std::ifstream f(gFolder / L"log.txt");
		int lines = 0;
		for(std::string line; std::getline(f, line);){
			if(!line.empty() && line.back() == '\r') line.pop_back();
			if(gpu.empty() && line.rfind("Vulkan device: ", 0) == 0) gpu = ", " + line.substr(15);
			if(lines || line.rfind("CRASH ", 0) == 0){ if(lines++ < 25) why += line + "\n"; }
			else if(!line.empty()){ last[0] = last[1]; last[1] = last[2]; last[2] = line; }
		}
	}
	wchar_t home[MAX_PATH];
	const DWORD length = GetEnvironmentVariableW(L"USERPROFILE", home, MAX_PATH);
	const std::string homeFolder = length && length < MAX_PATH ? fs::path(home).u8string() : std::string();
	std::string before, beforeShort;
	for(std::string &line : last){
		for(const auto &[from, to] : { std::pair(gFolder.u8string(), "."), std::pair(homeFolder, "~") })	// the name of the player is nobody's business
			if(from.size() > 3) for(size_t i; (i = line.find(from)) != std::string::npos;) line.replace(i, from.size(), to);
		if(!line.empty()){ before += line.substr(0, 300) + "\n"; beforeShort += line.substr(0, 120) + "\n"; }
	}
	why = beforeShort + why;

	const std::wstring text = (atStart ? L"The game could not start. If this is about Vulkan, a new driver for your graphics card may help.\n\n" + wide(before) : L"The game has stopped because of an error.\n") +
		L"\nDo you want to report it? A page on GitHub opens, already filled in. Nothing is published until you send it.\n\nPlease also add log.txt from the folder that opens.";
	if(MessageBoxW(nullptr, text.c_str(), TITLE, MB_YESNO | MB_ICONERROR | MB_SETFOREGROUND) != IDYES) return;
	const std::wstring report = std::wstring(ISSUES) + L"/new?template=problem.yml&title=" + encode("The game stopped: ") + L"&version=" + encode(version) + L"&system=" + encode(system + gpu) + L"&log=" + encode(why.substr(0, 900));
	ShellExecuteW(nullptr, nullptr, L"explorer.exe", (L"/select,\"" + (gFolder / L"log.txt").wstring() + L"\"").c_str(), nullptr, SW_SHOWNORMAL);
	ShellExecuteW(nullptr, L"open", report.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

int WINAPI
wWinMain(HINSTANCE, HINSTANCE, PWSTR, int)
{
	wchar_t self[4096];
	GetModuleFileNameW(nullptr, self, 4096);
	gFolder = fs::path(self).parent_path();
	SetCurrentDirectoryW(gFolder.c_str());
	CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
	std::error_code e;
	const fs::path test = gFolder / L"saves" / L".test";
	fs::create_directories(gFolder / L"saves", e);
	fs::create_directories(gFolder / L"cache", e);
	if(!std::ofstream(test)){
		say(L"This folder can't be written to. Move the game to another one, for example on the desktop:\n\n" + gFolder.wstring(), MB_ICONWARNING);
		return 1;
	}
	fs::remove(test, e);
	if((!fs::exists(gFolder / L"data/DATA/MAIN.SCM", e) || !fs::is_directory(gFolder / L"data/AUDIO/MUSIC", e)) && !import()) return 1;
	SetEnvironmentVariableW(L"LCS_DATA", (gFolder / L"data").c_str());
	SetEnvironmentVariableW(L"LCS_SAVE", (gFolder / L"saves").c_str());
	SetEnvironmentVariableW(L"RW_VK_CACHE_DIR", (gFolder / L"cache").c_str());
	fs::rename(gFolder / L"log.txt", gFolder / L"log-before.txt", e);
	const ULONGLONG from = GetTickCount64();
	const std::string version = lineOf(L"version.txt"), system = systemName();
	const DWORD code = wait(start(std::wstring(GAME) + L".exe", {}, L"log.txt", version + " | " + system + "\r\n"));
	if(code != 0 && code != STATUS_CONTROL_C_EXIT && code != DBG_TERMINATE_PROCESS) stopped(GetTickCount64() - from < 15000, version, system);	// the two: Windows is shutting down
	return code;
}
