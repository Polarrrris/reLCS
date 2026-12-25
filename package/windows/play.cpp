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

// Starts a program of this folder without a console; what it prints goes to a file
static HANDLE
start(const std::wstring &program, const std::vector<std::wstring> &arguments, const wchar_t *log)
{
	SECURITY_ATTRIBUTES inherit = { sizeof(inherit), nullptr, TRUE };
	HANDLE out = CreateFileW((gFolder / log).c_str(), GENERIC_WRITE, FILE_SHARE_READ, &inherit, CREATE_ALWAYS, 0, nullptr);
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
	const DWORD code = wait(start(L"reLCS.exe", {}, L"log.txt"));
	if(code != 0 && GetTickCount64() - from < 15000)
		say(L"The game could not start. If this is about Vulkan, a new driver for your graphics card may help. The end of log.txt:\n\n" + lastLines(gFolder / L"log.txt", 500), MB_ICONERROR);
	return code;
}
