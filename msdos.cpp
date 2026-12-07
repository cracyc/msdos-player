/*
	MS-DOS Player for Win32 console

	Author : Takeda.Toshiya
	Date   : 2009.11.09-
*/

#include "common.h"
#include "msdos.h"

void exit_handler();

#ifdef _MSC_VC6
void fatalerror(const char *format, ...)
{
	va_list ap;
	va_start(ap, format);
	vfprintf(stderr, format, ap);
	va_end(ap);
	exit_handler();
	exit(1);
}
void error(const char *format, ...)
{
	va_list ap;
	va_start(ap, format);
	fprintf(stderr, "error: ");
	vfprintf(stderr, format, ap);
	va_end(ap);
}
void nolog(const char *format, ...)
{
}
#else
#define fatalerror(...) { \
	fprintf(stderr, __VA_ARGS__); \
	exit_handler(); \
	exit(1); \
}
#define error(...) fprintf(stderr, "error: " __VA_ARGS__)
#define nolog(...)
#endif

//#define ENABLE_DEBUG_LOG
#ifdef ENABLE_DEBUG_LOG
	#define EXPORT_DEBUG_TO_FILE
	#define ENABLE_DEBUG_SYSCALL
//	#define ENABLE_DEBUG_UNIMPLEMENTED
	#define ENABLE_DEBUG_IOPORT
	#define ENABLE_DEBUG_OPEN_FILE
	
	#ifdef EXPORT_DEBUG_TO_FILE
		FILE* fp_debug_log = NULL;
	#else
		#define fp_debug_log stderr
	#endif
	#ifdef ENABLE_DEBUG_UNIMPLEMENTED
		#define unimplemented_10h fatalerror
		#define unimplemented_13h fatalerror
		#define unimplemented_14h fatalerror
		#define unimplemented_15h fatalerror
		#define unimplemented_16h fatalerror
		#define unimplemented_17h fatalerror
		#define unimplemented_1ah fatalerror
		#define unimplemented_21h fatalerror
		#define unimplemented_2fh fatalerror
		#define unimplemented_33h fatalerror
		#define unimplemented_67h fatalerror
		#define unimplemented_xms fatalerror
		#define unimplemented_bop fatalerror
	#endif
	bool debug_trace = false;
	
	#ifdef ENABLE_DEBUG_IOPORT
		int skip_debug_ioport = 0;
	#endif
#endif
#ifndef unimplemented_10h
	#define unimplemented_10h nolog
#endif
#ifndef unimplemented_13h
	#define unimplemented_13h nolog
#endif
#ifndef unimplemented_14h
	#define unimplemented_14h nolog
#endif
#ifndef unimplemented_15h
	#define unimplemented_15h nolog
#endif
#ifndef unimplemented_16h
	#define unimplemented_16h nolog
#endif
#ifndef unimplemented_17h
	#define unimplemented_17h nolog
#endif
#ifndef unimplemented_1ah
	#define unimplemented_1ah nolog
#endif
#ifndef unimplemented_21h
	#define unimplemented_21h nolog
#endif
#ifndef unimplemented_2fh
	#define unimplemented_2fh nolog
#endif
#ifndef unimplemented_33h
	#define unimplemented_33h nolog
#endif
#ifndef unimplemented_67h
	#define unimplemented_67h nolog
#endif
#ifndef unimplemented_xms
	#define unimplemented_xms nolog
#endif
#ifndef unimplemented_bop
	#define unimplemented_bop nolog
#endif

BOOL is_nt_40_or_later;
BOOL is_win2k_or_later;
BOOL is_winxp_or_later;
BOOL is_xp_64_or_later;
BOOL is_vista_or_later;
BOOL is_win10_or_later;
BOOL is_windows_x64;

#if 1
errno_t my_strcpy_s(char *dest, rsize_t dest_size, const char *src)
{
	strncpy(dest, src, dest_size - 1);
	dest[dest_size - 1] = '\0';
	return 0;
}

errno_t my_wcscpy_s(wchar_t *dest, rsize_t dest_size, const wchar_t *src)
{
	wcsncpy(dest, src, dest_size - 1);
	dest[dest_size - 1] = L'\0';
	return 0;
}

errno_t my_strcat_s(char *dest, rsize_t dest_size, const char *src)
{
	size_t len = strlen(dest);
	if(len < dest_size) {
		my_strcpy_s(dest + len, dest_size - len, src);
	}
	return 0;
}

errno_t my_wcscat_s(wchar_t *dest, rsize_t dest_size, const wchar_t *src)
{
	size_t len = wcslen(dest);
	if(len < dest_size) {
		my_wcscpy_s(dest + len, dest_size - len, src);
	}
	return 0;
}
#else
#define my_strcpy_s(dest, dest_size, src) strcpy_s((dest), (dest_size), (src))
#define my_wcscpy_s(dest, dest_size, src) wcscpy_s((dest), (dest_size), (src))
#define my_strcat_s(dest, dest_size, src) strcat_s((dest), (dest_size), (src))
#define my_wcscat_s(dest, dest_size, src) wcscat_s((dest), (dest_size), (src))
#endif

int my_snprintf(char* buffer, size_t count, const char* format, ...)
{
	// this is for pre C99 environment
	if(count == 0 || buffer == NULL) {
		return 0; 
	}
	va_list ap;
	va_start(ap, format);
	int res = _vsnprintf(buffer, count, format, ap);
	va_end(ap);
	buffer[count - 1] = '\0';
	return res;
}

#if 1
inline char *my_strchr(char *str, int chr)
{
	return (char *)_mbschr((unsigned char *)(str), (unsigned int)(chr));
}
inline const char *my_strchr(const char *str, int chr)
{
	return (const char *)_mbschr((const unsigned char *)(str), (unsigned int)(chr));
}
inline char *my_strrchr(char *str, int chr)
{
	return (char *)_mbsrchr((unsigned char *)(str), (unsigned int)(chr));
}
inline const char *my_strrchr(const char *str, int chr)
{
	return (const char *)_mbsrchr((const unsigned char *)(str), (unsigned int)(chr));
}
inline char *my_strstr(char *str, const char *search)
{
	return (char *)_mbsstr((unsigned char *)(str), (const unsigned char *)(search));
}
inline const char *my_strstr(const char *str, const char *search)
{
	return (const char *)_mbsstr((const unsigned char *)(str), (const unsigned char *)(search));
}
inline char *my_strcasestr(char *str, const char *search)
{
	int len1 = (int)_mbstrlen(str);
	int len2 = (int)_mbstrlen(search);
	
	for(int pos = 0; pos < len1 - len2 + 1; pos++) {
		if(_mbsnicmp((unsigned char *)str + pos, (const unsigned char *)search, len2) == 0) {
			return str + pos;
		}
	}
	return NULL;
}
inline const char *my_strcasestr(const char *str, const char *search)
{
	int len1 = (int)_mbstrlen(str);
	int len2 = (int)_mbstrlen(search);
	
	for(int pos = 0; pos < len1 - len2 + 1; pos++) {
		if(_mbsnicmp((const unsigned char *)str + pos, (const unsigned char *)search, len2) == 0) {
			return str + pos;
		}
	}
	return NULL;
}
inline char *my_strtok(char *tok, const char *del)
{
	return (char *)_mbstok((unsigned char *)(tok), (const unsigned char *)(del));
}
inline char* my_strtok_s(char *tok, const char *del, char** context)
{
#ifdef _MSC_VC6
	return strtok(tok, del);
#else
	return strtok_s(tok, del, context);
#endif
}
inline char *my_strupr(char *str)
{
	return (char *)_mbsupr((unsigned char *)(str));
}
#else
#define my_strchr(str, chr) strchr((str), (chr))
#define my_strrchr(str, chr) strrchr((str), (chr))
#define my_strstr(str, search) strstr((str), (search))
#define my_strcasestr(str, search) strcasestr((str), (search))
#define my_strtok(tok, del) strtok((tok), (del))
#define my_strtok_s(tok, del, context) strtok_s((tok), (del), (context))
#define my_strupr(str) _strupr((str))
#endif
#define array_length(array) (sizeof(array) / sizeof(array[0]))

inline bool my_str_endswith(const char *str, int chr)
{
	const char *ptr = my_strrchr(str, chr);
	return (ptr != NULL && *(ptr + 1) == '\0');
}

inline bool my_wcstr_endswith(const wchar_t *str, wchar_t chr)
{
	const wchar_t *ptr = wcsrchr(str, chr);
	return (ptr != NULL && *(ptr + 1) == L'\0');
}

#define USE_ACTIVE_CP_TO_FILE_APIS

#ifdef USE_ACTIVE_CP_TO_FILE_APIS
UINT uCodePageOEM = 0;

UINT GetFileApisCP()
{
	return GetConsoleOutputCP();
}
#else
#define GetFileApisCP() CP_OEMCP
#endif

bool msdos_is_legal_8dot3_name(const wchar_t *name, UINT uCodePage);
void msdos_generate_8dot3_name(const wchar_t *long_name, wchar_t *short_name, UINT uCodePage, bool is_dir);
inline void msdos_append_wide_path(wchar_t *base, size_t max_len, const wchar_t *part);
inline bool msdos_need_to_resolve_path(LPCSTR lpFileName, UINT uCodePage);
void msdos_resolve_generated_8dot3_path(const wchar_t *src_path, wchar_t *dst_path, size_t max_len, UINT uCodePage);
void msdos_resolve_mb_path_to_wide(LPCSTR lpFileName, LPWSTR wcResolvedPath, size_t max_len, UINT uCodePage);
inline bool msdos_is_unc_path(const char *path);
const char *msdos_file_name(const char *path);
char *msdos_strupr(char *str);

int MyWideCharToMultiByte(UINT CodePage, DWORD dwFlags, LPCWCH lpWideCharStr, int cchWideChar, LPSTR lpMultiByteStr, int cbMultiByte, LPCCH lpDefaultChar, LPBOOL lpUsedDefaultChar)
{
	int nResult = 0;
	if(dwFlags & WC_NO_BEST_FIT_CHARS) {
		if(is_win2k_or_later) {
			if((nResult = WideCharToMultiByte(CodePage, dwFlags, lpWideCharStr, cchWideChar, lpMultiByteStr, cbMultiByte, lpDefaultChar, lpUsedDefaultChar)) != 0) {
				return nResult;
			}
			if(GetLastError() != ERROR_INVALID_FLAGS) {
				return 0;
			}
		}
		dwFlags &= ~WC_NO_BEST_FIT_CHARS;
		lpDefaultChar = NULL;
		lpUsedDefaultChar = NULL;
	}
	return WideCharToMultiByte(CodePage, dwFlags, lpWideCharStr, cchWideChar, lpMultiByteStr, cbMultiByte, lpDefaultChar, lpUsedDefaultChar);
}

UINT MyGetDriveType(int drv)
{
	if(drv >= 0 && drv < 26) {
		char volume[] = "A:\\";
		char local[] = "A:";
		char remote[1024];
		DWORD length = sizeof(remote);
		
		volume[0] = local[0] = 'A' + drv;
		
		if(WNetGetConnectionA(local, remote, &length) == ERROR_NOT_CONNECTED) {
			return GetDriveTypeA(volume);
		}
		return DRIVE_REMOTE;
	}
	return DRIVE_NO_ROOT_DIR;
}

HANDLE MyCreateFileA(LPCSTR lpFileName, DWORD dwDesiredAccess, DWORD dwShareMode, LPSECURITY_ATTRIBUTES lpSecurityAttributes, DWORD dwCreationDisposition, DWORD dwFlagsAndAttributes, HANDLE hTemplateFile)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(lpFileName, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(lpFileName, wcFilePath, MAX_PATH, uCodePage);
		return CreateFileW(wcFilePath, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
	}
	return CreateFileA(lpFileName, dwDesiredAccess, dwShareMode, lpSecurityAttributes, dwCreationDisposition, dwFlagsAndAttributes, hTemplateFile);
}

BOOL MyDeleteFileA(LPCSTR lpFileName)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(lpFileName, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(lpFileName, wcFilePath, MAX_PATH, uCodePage);
		return DeleteFileW(wcFilePath);
	}
	return DeleteFileA(lpFileName);
}

HANDLE MyFindFirstFileA(LPCSTR lpFileName, LPWIN32_FIND_DATAA lpFindFileData)
{
	HANDLE hFind = INVALID_HANDLE_VALUE;
	WIN32_FIND_DATAW fd = {0};
	wchar_t wcFileName[MAX_PATH];
	UINT uCodePage = GetFileApisCP();
	
	msdos_resolve_mb_path_to_wide(lpFileName, wcFileName, MAX_PATH, uCodePage);
	
	if((hFind = FindFirstFileW(wcFileName, &fd)) != INVALID_HANDLE_VALUE) {
		lpFindFileData->dwFileAttributes = fd.dwFileAttributes;
		lpFindFileData->ftCreationTime = fd.ftCreationTime;
		lpFindFileData->ftLastAccessTime = fd.ftLastAccessTime;
		lpFindFileData->ftLastWriteTime = fd.ftLastWriteTime;
		lpFindFileData->nFileSizeHigh = fd.nFileSizeHigh;
		lpFindFileData->nFileSizeLow = fd.nFileSizeLow;
		lpFindFileData->cFileName[0] = lpFindFileData->cAlternateFileName[0] = '\0';
		
		MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, fd.cFileName, -1, lpFindFileData->cFileName, MAX_PATH, NULL, NULL);
		if(fd.cAlternateFileName[0] != '\0') {
			MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, fd.cAlternateFileName, -1, lpFindFileData->cAlternateFileName, 14, NULL, NULL);
			// Check if cAlternateFileName contains invalid characters with current code page
			if(my_strchr(lpFindFileData->cAlternateFileName, '?') != NULL) {
				lpFindFileData->cAlternateFileName[0] = '\0';
			}
		}
#ifdef USE_ACTIVE_CP_TO_FILE_APIS
		// Check if cFileName is not legal as 8do3 name though cAlternateFileName is empty
		if(lpFindFileData->cAlternateFileName[0] == '\0' && !msdos_is_legal_8dot3_name(fd.cFileName, uCodePage)) {
			bool is_dir = ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
			msdos_generate_8dot3_name(fd.cFileName, wcFileName, uCodePage, is_dir);
			MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcFileName, -1, lpFindFileData->cAlternateFileName, 14, NULL, NULL);
		}
		// Check if cFileName contains non-ANSI characters
		if(my_strchr(lpFindFileData->cFileName, '?')) {
			if(lpFindFileData->cAlternateFileName[0] != '\0' && my_strchr(lpFindFileData->cAlternateFileName, '?') == NULL) {
				my_strcpy_s(lpFindFileData->cFileName, sizeof(lpFindFileData->cFileName), lpFindFileData->cAlternateFileName);
				lpFindFileData->cAlternateFileName[0] = '\0';
			}
		}
#endif
	}
	return hFind;
}

BOOL MyFindNextFileA(HANDLE hFindFile, LPWIN32_FIND_DATAA lpFindFileData)
{
	BOOL bResult = FALSE;
	WIN32_FIND_DATAW fd = {0};
	wchar_t wcFileName[MAX_PATH];
	UINT uCodePage = GetFileApisCP();
	
	if((bResult = FindNextFileW(hFindFile, &fd)) != 0) {
		lpFindFileData->dwFileAttributes = fd.dwFileAttributes;
		lpFindFileData->ftCreationTime = fd.ftCreationTime;
		lpFindFileData->ftLastAccessTime = fd.ftLastAccessTime;
		lpFindFileData->ftLastWriteTime = fd.ftLastWriteTime;
		lpFindFileData->nFileSizeHigh = fd.nFileSizeHigh;
		lpFindFileData->nFileSizeLow = fd.nFileSizeLow;
		lpFindFileData->cFileName[0] = lpFindFileData->cAlternateFileName[0] = '\0';
		
		MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, fd.cFileName, -1, lpFindFileData->cFileName, MAX_PATH, NULL, NULL);
		if(fd.cAlternateFileName[0] != '\0') {
			MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, fd.cAlternateFileName, -1, lpFindFileData->cAlternateFileName, 14, NULL, NULL);
			// Check if cAlternateFileName contains invalid characters with current code page
			if(my_strchr(lpFindFileData->cAlternateFileName, '?') != NULL) {
				lpFindFileData->cAlternateFileName[0] = '\0';
			}
		}
#ifdef USE_ACTIVE_CP_TO_FILE_APIS
		// Check if cFileName is not legal as 8do3 name though cAlternateFileName is empty
		if(lpFindFileData->cAlternateFileName[0] == '\0' && !msdos_is_legal_8dot3_name(fd.cFileName, uCodePage)) {
			bool is_dir = ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
			msdos_generate_8dot3_name(fd.cFileName, wcFileName, uCodePage, is_dir);
			MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcFileName, -1, lpFindFileData->cAlternateFileName, 14, NULL, NULL);
		}
		// Check if cFileName contains non-ANSI characters
		if(my_strchr(lpFindFileData->cFileName, '?')) {
			if(lpFindFileData->cAlternateFileName[0] != '\0' && my_strchr(lpFindFileData->cAlternateFileName, '?') == NULL) {
				my_strcpy_s(lpFindFileData->cFileName, sizeof(lpFindFileData->cFileName), lpFindFileData->cAlternateFileName);
				lpFindFileData->cAlternateFileName[0] = '\0';
			}
		}
#endif
	}
	return bResult;
}

BOOL MyGetSingleLevelLongName(LPCSTR lpszShortPath, LPSTR lpszLongName, DWORD ccBuffer)
{
	if(lpszShortPath[0] != '\0' && lpszShortPath[1] == ':') {
		if(lpszShortPath[2] == '\0' || (lpszShortPath[2] == '\\' && lpszShortPath[3] == '\0')) {
			return FALSE;
		}
	}
	if(msdos_is_unc_path(lpszShortPath)) {
		const char *p = lpszShortPath + 2;
		const char *slash1 = my_strchr(p, '\\');
		if(slash1 == NULL) {
			return FALSE; // only "\\SERVER"
		}
		const char *slash2 = my_strchr(slash1 + 1, '\\');
		if(slash2 == NULL || *(slash2 + 1) == '\0') {
			return FALSE; // "\\SERVER\SHARE" or "\\SERVER\SHARE\"
		}
	}
	
	UINT uCodePage = GetFileApisCP();
	wchar_t wcResolvedPath[MAX_PATH];
	msdos_resolve_mb_path_to_wide(lpszShortPath, wcResolvedPath, MAX_PATH, uCodePage);
	
	WIN32_FIND_DATAW fd = {0};
	HANDLE hFind = FindFirstFileW(wcResolvedPath, &fd);
	if(hFind != INVALID_HANDLE_VALUE) {
		FindClose(hFind);
		BOOL used_default = FALSE;
		char mb_name[MAX_PATH];
		if(MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, fd.cFileName, -1, mb_name, MAX_PATH, NULL, &used_default) > 0 && !used_default && my_strchr(mb_name, '?') == NULL) {
			my_strcpy_s(lpszLongName, ccBuffer, mb_name);
			return TRUE;
		}
	}
	return FALSE;
}

DWORD MyOldGetLongPathNameA(LPCSTR lpszShortPath, LPSTR lpszLongPath, DWORD cchBuffer)
{
	// Windows NT 4 does not support GetLongPathNameA
	// http://www.expertmg.co.jp/html/cti/vctips/file.htm
	
	char szTempLongName[1024];
	char szTempShortPath[1024];
	char szLongPath[1024] = {0};
	char szTempPath[1024];
	LPSTR lpSeparator = NULL;
	DWORD dwLength;
	int nPos;
	
	my_strcpy_s(szTempShortPath, sizeof(szTempShortPath), lpszShortPath);
	
	while((lpSeparator = my_strstr(szTempShortPath, "\\.\\")) != NULL) {
		my_strcpy_s(szTempPath, sizeof(szTempPath), lpSeparator + 2);
		my_strcpy_s(lpSeparator, sizeof(szTempShortPath) - (lpSeparator - szTempShortPath), szTempPath);
	}
	do {
		lpSeparator = my_strrchr(szTempShortPath, '\\');
		
		if(!MyGetSingleLevelLongName(szTempShortPath, szTempLongName, sizeof(szTempLongName))) {
			LPCSTR lpLastPart = (lpSeparator != NULL) ? (lpSeparator + 1) : szTempShortPath;
			my_strcpy_s(szTempLongName, sizeof(szTempLongName), lpLastPart);
		}
		if(strlen(szLongPath) == 0) {
			my_strcpy_s(szLongPath, sizeof(szLongPath), szTempLongName);
		} else {
			if(my_str_endswith(szTempLongName, '\\')) {
				my_snprintf(szTempPath, sizeof(szTempPath), "%s%s", szTempLongName, szLongPath);
			} else {
				my_snprintf(szTempPath, sizeof(szTempPath), "%s\\%s", szTempLongName, szLongPath);
			}
			my_strcpy_s(szLongPath, sizeof(szLongPath), szTempPath);
		}
		if(lpSeparator != NULL) {
			if((nPos = lpSeparator - szTempShortPath) == 0) {
				break;
			}
			if(nPos == 2 && szTempShortPath[1] == ':') {
				szTempShortPath[nPos] = '\0';
				my_snprintf(szTempPath, sizeof(szTempPath), "%s\\%s", szTempShortPath, szLongPath);
				my_strcpy_s(szLongPath, sizeof(szLongPath), szTempPath);
				break; 
			}
			szTempShortPath[nPos] = '\0';
		}
	} while(lpSeparator != NULL);
	
	if((dwLength = (DWORD)strlen(szLongPath)) >= cchBuffer) {
		return dwLength + 1;
	}
	my_strcpy_s(lpszLongPath, cchBuffer, szLongPath);
	return dwLength;
}

DWORD MyGetLongPathNameA(LPCSTR lpszShortPath, LPSTR lpszLongPath, DWORD cchBuffer)
{
#if 0
	char szTempPath[1024];
	
#ifdef USE_ACTIVE_CP_TO_FILE_APIS
	if(is_win2k_or_later && uCodePageOEM == GetFileApisCP() && my_strstr(lpszShortPath, "~1") == NULL)
#else
	if(is_win2k_or_later && my_strstr(lpszShortPath, "~1") == NULL)
#endif
	{
		HMODULE hLibrary = NULL;
		typedef DWORD (WINAPI* GetLongPathNameFunction)(LPCSTR, LPSTR, DWORD);
		GetLongPathNameFunction lpfnGetLongPathNameA = NULL;
		
		if((hLibrary = GetModuleHandleA("Kernel32.dll")) != NULL) {
			DWORD dwResult = 0;
			my_strcpy_s(szTempPath, sizeof(szTempPath), lpszShortPath);
			if((lpfnGetLongPathNameA = reinterpret_cast<GetLongPathNameFunction>(::GetProcAddress(hLibrary, "GetLongPathNameA"))) != NULL) {
				dwResult = lpfnGetLongPathNameA(szTempPath, szTempPath, cchBuffer);
			}
			if(dwResult != 0 && my_strchr(szTempPath, '?') == NULL) {
				my_strcpy_s(lpszLongPath, cchBuffer, szTempPath);
				return dwResult;
			}
		}
	}
#endif
	return MyOldGetLongPathNameA(lpszShortPath, lpszLongPath, cchBuffer);
}

DWORD MyGetShortPathNameW(LPCWSTR lpszLongPath, LPWSTR lpszShortPath, DWORD cchBuffer);
int my_access(const char *path, int mode);

DWORD MyGetShortPathNameA(LPCSTR lpszLongPath, LPSTR lpszShortPath, DWORD cchBuffer)
{
	wchar_t wcLongPath[1024], wcShortPath[1024];
	UINT uCodePage = GetFileApisCP();
	
	MultiByteToWideChar(uCodePage, 0, lpszLongPath, -1, wcLongPath, 1024);
	
	if(MyGetShortPathNameW(wcLongPath, wcShortPath, 1024) != 0) {
		if(MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcShortPath, -1, lpszShortPath, cchBuffer, NULL, NULL) != 0) {
			return (DWORD)strlen(lpszShortPath);
		}
	}
	return 0;
}

static DWORD MyGetShortPathNameW_sub(LPCWSTR lpszLongPath, LPWSTR lpszShortPath, DWORD cchBuffer)
{
	typedef DWORD (WINAPI *GetShortPathNameWFunction)(LPCWSTR, LPWSTR, DWORD);
	static GetShortPathNameWFunction lpfnGetShortPathNameW = NULL;
	static bool initialized = false;
	
	if(!initialized) {
		HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
		if(hLibrary) {
			lpfnGetShortPathNameW = reinterpret_cast<GetShortPathNameWFunction>(::GetProcAddress(hLibrary, "GetShortPathNameW"));
		}
		initialized = true;
	}
	if(!lpfnGetShortPathNameW) {
		// Windows NT 3.1 fallback
		DWORD len = (DWORD)wcslen(lpszLongPath);
		if(len + 1 > cchBuffer) {
			return len + 1;
		}
		my_wcscpy_s(lpszShortPath, cchBuffer, lpszLongPath);
		return len;
	}
	
	wchar_t szTempPath[1024], szShortPath[1024];
	LPWSTR lpSeparator;
	
	if(_waccess(lpszLongPath, 0) == 0) {
		return lpfnGetShortPathNameW(lpszLongPath, lpszShortPath, cchBuffer);
	}
	my_wcscpy_s(szTempPath, array_length(szTempPath), lpszLongPath);
	lpSeparator = wcsrchr(szTempPath, L'\\');
	if(lpSeparator != NULL && *(lpSeparator + 1) == L'\0') {
		LPWSTR lpTemp = lpSeparator;
		*lpSeparator = L'\0';
		lpSeparator = wcsrchr(szTempPath, L'\\');
		*lpTemp = L'\\';
	}
	if(lpSeparator != NULL) {
		int nPos = lpSeparator - szTempPath;
		if(nPos == 0 || (nPos == 2 && szTempPath[1] == L':')) {
			return lpfnGetShortPathNameW(lpszLongPath, lpszShortPath, cchBuffer);
		}
		*lpSeparator = L'\0';
		DWORD dwResult = MyGetShortPathNameW_sub(szTempPath, szShortPath, 1024);
		*lpSeparator = L'\\';
		if(dwResult) {
			my_wcscpy_s(lpszShortPath, cchBuffer, szShortPath);
			my_wcscat_s(lpszShortPath, cchBuffer, L"\\");
			my_wcscat_s(lpszShortPath, cchBuffer, lpSeparator + 1);
			return (DWORD)wcslen(lpszShortPath);
		}
	}
	return lpfnGetShortPathNameW(lpszLongPath, lpszShortPath, cchBuffer);
}

DWORD MyGetShortPathNameW(LPCWSTR lpszLongPath, LPWSTR lpszShortPath, DWORD cchBuffer)
{
	wchar_t resolved_input[1024], os_short[1024], result[1024] = {0}, resolved_progress[1024] = {0};
	UINT uCodePage = GetFileApisCP();
	
	msdos_resolve_generated_8dot3_path(lpszLongPath, resolved_input, array_length(resolved_input), uCodePage);
	
	DWORD res = MyGetShortPathNameW_sub(resolved_input, os_short, array_length(os_short));
	if(res == 0 || res >= array_length(os_short)) {
		return res;
	}
	
	wchar_t *p = os_short;
	if(p[0] != L'\0' && p[1] == L':') {
		result[0] = p[0];
		result[1] = L':';
		result[2] = L'\0';
		p += 2;
		if(*p == L'\\' || *p == L'/') {
			my_wcscat_s(result, array_length(result), L"\\");
			p++;
		}
	} else if((p[0] == L'\\' || p[0] == L'/') && (p[1] == L'\\' || p[1] == L'/')) {
		my_wcscpy_s(lpszShortPath, cchBuffer, os_short);
		return res;
	} else if(*p == L'\\' || *p == L'/') {
		my_wcscpy_s(result, array_length(result), L"\\");
		p++;
	}
	my_wcscpy_s(resolved_progress, array_length(resolved_progress), result);
	
	size_t os_len = wcslen(os_short);
	bool has_trailing_slash = (os_len > 3 && (os_short[os_len - 1] == L'\\' || os_short[os_len - 1] == L'/'));
	
	while(*p != L'\0') {
		while(*p == L'\\' || *p == L'/') {
			p++;
		}
		if(*p == L'\0') {
			break;
		}
		wchar_t *next_sep = wcspbrk(p, L"\\/");
		if(next_sep != NULL) {
			*next_sep = L'\0';
		}
		msdos_append_wide_path(resolved_progress, array_length(resolved_progress), p);
		
		wchar_t part[MAX_PATH];
		if(wcscmp(p, L".") != 0 && wcscmp(p, L"..") != 0 && !msdos_is_legal_8dot3_name(p, uCodePage)) {
			bool is_dir = (next_sep != NULL) || has_trailing_slash;
			if(!is_dir) {
				DWORD attr = GetFileAttributesW(resolved_progress);
				if(attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY)) {
					is_dir = true;
				}
			}
			msdos_generate_8dot3_name(p, part, uCodePage, is_dir);
		} else {
			my_wcscpy_s(part, MAX_PATH, p);
		}
		msdos_append_wide_path(result, array_length(result), part);
		
		if(next_sep == NULL) {
			break;
		}
		p = next_sep + 1;
	}
	if(has_trailing_slash && !my_wcstr_endswith(result, L'\\')) {
		my_wcscat_s(result, array_length(result), L"\\");
	}
	DWORD out_len = (DWORD)wcslen(result);
	if(out_len + 1 >= cchBuffer) {
		return 0;
	}
	my_wcscpy_s(lpszShortPath, cchBuffer, result);
	return out_len;
}

DWORD MyGetFullPathNameA(LPCSTR lpFileName, DWORD nBufferLength, LPSTR lpBuffer, LPSTR *lpFilePart)
{
	DWORD dwResult = 0;
	UINT uCodePage = GetFileApisCP();
	wchar_t wcFileName[MAX_PATH];
	wchar_t wcBuffer[MAX_PATH];
	wchar_t wcShortPath[MAX_PATH];
	char szShortPath[MAX_PATH];
	
	msdos_resolve_mb_path_to_wide(lpFileName, wcFileName, MAX_PATH, uCodePage);
	if(GetFullPathNameW(wcFileName, MAX_PATH, wcBuffer, NULL) != 0 && MyGetShortPathNameW(wcBuffer, wcShortPath, MAX_PATH) != 0) {
		MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcShortPath, -1, szShortPath, MAX_PATH, NULL, NULL);
		if((dwResult = MyOldGetLongPathNameA(szShortPath, lpBuffer, nBufferLength)) == 0) {
			my_strcpy_s(lpBuffer, nBufferLength, szShortPath);
			dwResult = (DWORD)strlen(lpBuffer);
		}
		if(lpFilePart) {
			LPSTR lpLastSlash = my_strrchr(lpBuffer, '\\');
			if(lpLastSlash && *(lpLastSlash + 1) != '\0') {
				*lpFilePart = lpLastSlash + 1;
			} else {
				*lpFilePart = NULL; // no file part
			}
		}
		return dwResult;
	}
	return 0;
}

DWORD MyGetModuleFileNameA(HMODULE hModule, LPSTR lpFilename, DWORD nSize)
{
	DWORD dwResult = 0;
	UINT uCodePage = GetFileApisCP();
	wchar_t wcFilename[MAX_PATH];
	wchar_t wcShortPath[MAX_PATH];
	wchar_t *p;
	char szShortPath[MAX_PATH];
	
	if(GetModuleFileNameW(hModule, wcFilename, MAX_PATH) != 0) {
		while((p = wcsstr(wcFilename, L"\\.\\")) != NULL) {
			my_wcscpy_s(wcShortPath, array_length(wcShortPath), p + 2);
			my_wcscpy_s(p, array_length(wcFilename) - (p - wcFilename), wcShortPath);
		}
		if(MyGetShortPathNameW(wcFilename, wcShortPath, MAX_PATH) != 0) {
			MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcShortPath, -1, szShortPath, MAX_PATH, NULL, NULL);
			if((dwResult = MyOldGetLongPathNameA(szShortPath, lpFilename, nSize)) == 0) {
				my_strcpy_s(lpFilename, nSize, szShortPath);
				dwResult = (DWORD)strlen(lpFilename);
			}
			return dwResult;
		}
	}
	return 0;
}

UINT MyGetTempFileNameA(LPCSTR lpPathName, LPCSTR lpPrefixString, UINT uUnique, LPSTR lpTempFileName)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(lpPathName, uCodePage)) {
		wchar_t wcPathName[MAX_PATH];
		wchar_t wcPrefixString[MAX_PATH];
		wchar_t wcTempFileName[MAX_PATH];
		wchar_t wcShortTempFileName[MAX_PATH];
		UINT uResult;
		
		msdos_resolve_mb_path_to_wide(lpPathName, wcPathName, MAX_PATH, uCodePage);
		MultiByteToWideChar(uCodePage, 0, lpPrefixString, -1, wcPrefixString, MAX_PATH);
		if((uResult = GetTempFileNameW(wcPathName, wcPrefixString, uUnique, wcTempFileName)) != 0) {
			if(MyGetShortPathNameW(wcTempFileName, wcShortTempFileName, MAX_PATH) != 0) {
				MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcShortTempFileName, -1, lpTempFileName, MAX_PATH, NULL, NULL);
			} else {
				MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcTempFileName, -1, lpTempFileName, MAX_PATH, NULL, NULL);
			}
		}
		return uResult;
	}
	return GetTempFileNameA(lpPathName, lpPrefixString, uUnique, lpTempFileName);
}

DWORD MyGetFileAttributesA(LPCSTR lpFileName)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(lpFileName, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(lpFileName, wcFilePath, MAX_PATH, uCodePage);
		return GetFileAttributesW(wcFilePath);
	}
	return GetFileAttributesA(lpFileName);
}

BOOL MySetFileAttributesA(LPCSTR lpFileName, DWORD dwFileAttributes)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(lpFileName, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(lpFileName, wcFilePath, MAX_PATH, uCodePage);
		return SetFileAttributesW(wcFilePath, dwFileAttributes);
	}
	return SetFileAttributesA(lpFileName, dwFileAttributes);
}

BOOL MyGetVolumePathNameW(LPCWSTR lpszFileName, LPWSTR lpszVolumePathName, DWORD cchBufferLength)
{
	typedef BOOL(WINAPI *GetVolumePathNameWFunction)(LPCWSTR, LPWSTR, DWORD);
	static GetVolumePathNameWFunction lpfnGetVolumePathNameW = NULL;
	static bool initialized = false;
	
	if(!initialized) {
		HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
		if(hLibrary) {
			lpfnGetVolumePathNameW = reinterpret_cast<GetVolumePathNameWFunction>(::GetProcAddress(hLibrary, "GetVolumePathNameW"));
		}
		initialized = true;
	}
	if(lpfnGetVolumePathNameW) {
		return lpfnGetVolumePathNameW(lpszFileName, lpszVolumePathName, cchBufferLength);
	}
	return FALSE;
}

BOOL MyGetVolumePathNameA(LPCSTR lpszFileName, LPSTR lpszVolumePathName, DWORD cchBufferLength)
{
	UINT uCodePage = GetFileApisCP();
	wchar_t wcFileName[MAX_PATH];
	wchar_t wcVolumePathName[MAX_PATH];
	
	msdos_resolve_mb_path_to_wide(lpszFileName, wcFileName, MAX_PATH, uCodePage);
	
	if(MyGetVolumePathNameW(wcFileName, wcVolumePathName, MAX_PATH)) {
		WideCharToMultiByte(uCodePage, 0, wcVolumePathName, -1, lpszVolumePathName, cchBufferLength, NULL, NULL);
		return TRUE;
	}
	return FALSE;
}

const char *MyGetVolumePathNameA(LPCSTR lpRootPathName)
{
	static char szVolumePath[MAX_PATH];
	
	if(msdos_is_unc_path(lpRootPathName)) {
		// Create "\\SERVER\SHARE\"
		if(MyGetVolumePathNameA(lpRootPathName, szVolumePath, MAX_PATH)) {
			if(!my_str_endswith(szVolumePath, '\\')) {
				my_strcat_s(szVolumePath, sizeof(szVolumePath), "\\");
			}
			return szVolumePath;
		}
		my_strcpy_s(szVolumePath, sizeof(szVolumePath), lpRootPathName);
		for(int i = 0; szVolumePath[i] != '\0'; i++) {
			if(szVolumePath[i] == '/') szVolumePath[i] = '\\';
		}
		char *pServer = szVolumePath + 2;
		char *pShare = my_strchr(pServer, '\\');
		if(pShare != NULL) {
			char *pEnd = my_strchr(pShare + 1, '\\');
			if(pEnd != NULL) {
				*(pEnd + 1) = '\0';
			} else {
				my_strcat_s(szVolumePath, sizeof(szVolumePath), "\\");
			}
			return szVolumePath;
		}
	}
	if(lpRootPathName[0] >= 'A' && lpRootPathName[0] <= 'Z' && lpRootPathName[1] == ':') {
		my_snprintf(szVolumePath, sizeof(szVolumePath), "%c:\\", lpRootPathName[0]);
	} else if(lpRootPathName[0] >= 'a' && lpRootPathName[0] <= 'z' && lpRootPathName[1] == ':') {
		my_snprintf(szVolumePath, sizeof(szVolumePath), "%c:\\", (lpRootPathName[0] - 'a') + 'A');
	} else if(MyGetFullPathNameA(lpRootPathName, MAX_PATH, szVolumePath, NULL) >= 3 && szVolumePath[1] == ':' && szVolumePath[2] == '\\') {
		// Just in case...
		if(szVolumePath[0] >= 'a' && szVolumePath[0] <= 'z') {
			szVolumePath[0] = (szVolumePath[0] - 'a') + 'A';
		}
		szVolumePath[3] = '\0';
	} else if(MyGetVolumePathNameA(lpRootPathName, szVolumePath, MAX_PATH)) {
		// Just in case...
		if(strlen(szVolumePath) >= 3 && szVolumePath[1] == ':' && szVolumePath[2] == '\\') {
			if(szVolumePath[0] >= 'a' && szVolumePath[0] <= 'z') {
				szVolumePath[0] = (szVolumePath[0] - 'a') + 'A';
			}
		}
		if(!my_str_endswith(szVolumePath, '\\')) {
			my_strcat_s(szVolumePath, sizeof(szVolumePath), "\\");
		}
	} else {
		my_snprintf(szVolumePath, sizeof(szVolumePath), "%c:\\", 'A' + _getdrive() - 1);
	}
	return szVolumePath;
}

int my_access(const char *path, int mode)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(path, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(path, wcFilePath, MAX_PATH, uCodePage);
		return _waccess(wcFilePath, mode);
	}
	return _access(path, mode);
}

FILE *my_fopen(const char *filename, const char *mode)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(filename, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		wchar_t wcMode[32];
		msdos_resolve_mb_path_to_wide(filename, wcFilePath, MAX_PATH, uCodePage);
		MultiByteToWideChar(uCodePage, 0, mode, -1, wcMode, 32);
		return _wfopen(wcFilePath, wcMode);
	}
	return fopen(filename, mode);
}

char *my_getdcwd(int drive, char *buffer, int maxlen)
{
	UINT uCodePage = GetFileApisCP();
	wchar_t wcBuffer[MAX_PATH];
	wchar_t wcShortPath[MAX_PATH];
	char szShortPath[MAX_PATH];
	
	if(_wgetdcwd(drive, wcBuffer, MAX_PATH) != NULL && MyGetShortPathNameW(wcBuffer, wcShortPath, MAX_PATH) != 0) {
		MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcShortPath, -1, szShortPath, MAX_PATH, NULL, NULL);
		if(MyOldGetLongPathNameA(szShortPath, buffer, maxlen) == 0) {
			my_strcpy_s(buffer, maxlen, szShortPath);
		}
		return buffer;
	}
	return NULL;
}

char *my_getcwd(char *buffer,int maxlen)
{
	UINT uCodePage = GetFileApisCP();
	wchar_t wcBuffer[MAX_PATH];
	wchar_t wcShortPath[MAX_PATH];
	char szShortPath[MAX_PATH];
	
	if(_wgetcwd(wcBuffer, MAX_PATH) != NULL && MyGetShortPathNameW(wcBuffer, wcShortPath, MAX_PATH) != 0) {
		MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wcShortPath, -1, szShortPath, MAX_PATH, NULL, NULL);
		if(MyOldGetLongPathNameA(szShortPath, buffer, maxlen) == 0) {
			my_strcpy_s(buffer, maxlen, szShortPath);
		}
		return buffer;
	}
	return NULL;
}

int my_open(const char *filename, int oflag)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(filename, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(filename, wcFilePath, MAX_PATH, uCodePage);
		return _wopen(wcFilePath, oflag);
	}
	return _open(filename, oflag);
}

int my_open(const char *filename, int oflag, int pmode)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(filename, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(filename, wcFilePath, MAX_PATH, uCodePage);
		return _wopen(wcFilePath, oflag, pmode);
	}
	return _open(filename, oflag, pmode);
}

int my_rename(const char *oldname, const char *newname)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(oldname, uCodePage) || msdos_need_to_resolve_path(newname, uCodePage)) {
		wchar_t wcOldName[MAX_PATH], wcNewName[MAX_PATH];
		msdos_resolve_mb_path_to_wide(oldname, wcOldName, MAX_PATH, uCodePage);
		msdos_resolve_mb_path_to_wide(newname, wcNewName, MAX_PATH, uCodePage);
		return _wrename(wcOldName, wcNewName);
	}
	return rename(oldname, newname);
}

int my_remove(const char *path)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(path, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(path, wcFilePath, MAX_PATH, uCodePage);
		return _wremove(wcFilePath);
	}
	return remove(path);
}

int my_chdir(const char *dirname)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(dirname, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(dirname, wcFilePath, MAX_PATH, uCodePage);
		return _wchdir(wcFilePath);
	}
	return _chdir(dirname);
}

int my_mkdir(const char *dirname)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(dirname, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(dirname, wcFilePath, MAX_PATH, uCodePage);
		return _wmkdir(wcFilePath);
	}
	return _mkdir(dirname);
}

int my_rmdir(const char *dirname)
{
	UINT uCodePage = GetFileApisCP();
	if(msdos_need_to_resolve_path(dirname, uCodePage)) {
		wchar_t wcFilePath[MAX_PATH];
		msdos_resolve_mb_path_to_wide(dirname, wcFilePath, MAX_PATH, uCodePage);
		return _wrmdir(wcFilePath);
	}
	return _rmdir(dirname);
}

HWND MyImmGetDefaultIMEWnd(HWND hWnd)
{
	if(is_winxp_or_later) {
		typedef HWND (WINAPI* ImmGetDefaultIMEWndFunction)(HWND);
		static ImmGetDefaultIMEWndFunction lpfnImmGetDefaultIMEWnd = NULL;
		static bool initialized = false;
		
		if(!initialized) {
			HMODULE hLibrary = LoadLibraryA("Imm32.dll");
			if(hLibrary) {
				lpfnImmGetDefaultIMEWnd = reinterpret_cast<ImmGetDefaultIMEWndFunction>(::GetProcAddress(hLibrary, "ImmGetDefaultIMEWnd"));
			}
			initialized = true;
		}
		if(lpfnImmGetDefaultIMEWnd) {
			return lpfnImmGetDefaultIMEWnd(hWnd);
		}
	}
	return 0;
}

BOOL KeyPressed(int vk)
{
	return ((GetAsyncKeyState(vk) & 0x8000) != 0);
}

BOOL KeyLocked(int vk)
{
	return ((GetKeyState(vk) & 0x0001) != 0);
}

bool check_file_extension(const char *file_path, const char *ext)
{
	if(ext) {
		int nam_len = (int)strlen(file_path);
		int ext_len = (int)strlen(ext);
		return (nam_len >= ext_len && _strnicmp(&file_path[nam_len - ext_len], ext, ext_len) == 0);
	} else {
		const char *name = my_strrchr(file_path, '\\');
		return (my_strrchr(name ? name + 1 : file_path, '.') == NULL);
	}
}

// IBM5550 Taiwan
// DOS = 938, Windows = 20003

UINT code_page_to_win32(UINT cp)
{
	if(cp == 938) {
		cp = 20003;
	}
	return cp;
}

UINT code_page_from_win32(UINT cp)
{
	if(cp == 20003) {
		cp = 938;
	}
	return cp;
}

UINT get_input_code_page()
{
	UINT cp = GetConsoleCP();
	cp = code_page_from_win32(cp);
	return cp;
}

BOOL set_input_code_page(UINT cp)
{
	restore_input_cp = (input_cp != cp);
	cp = code_page_to_win32(cp);
	return SetConsoleCP(cp);
}

UINT get_output_code_page()
{
	UINT cp = GetConsoleOutputCP();
	cp = code_page_from_win32(cp);
	return cp;
}

BOOL set_output_code_page(UINT cp)
{
	restore_output_cp = (output_cp != cp);
	cp = code_page_to_win32(cp);
	return SetConsoleOutputCP(cp);
}

int get_multibyte_code_page()
{
	int cp = _getmbcp();
	cp = (int)code_page_from_win32((UINT)cp);
	return cp;
}

int set_multibyte_code_page(int cp)
{
	restore_multibyte_cp = (multibyte_cp != cp);
	cp = (int)code_page_to_win32((UINT)cp);
	return _setmbcp(cp);
}

#if defined(__MINGW32__)
extern "C" int _CRT_glob = 0;
#endif

/*
	kludge for "more-standardized" C++
*/
#if !defined(_MSC_VER)
inline int kludge_min(int a, int b) { return (a<b ? a:b); }
inline int kludge_max(int a, int b) { return (a>b ? a:b); }
#define min(a,b) kludge_min(a,b)
#define max(a,b) kludge_max(a,b)
#elif _MSC_VER >= 1400
void ignore_invalid_parameters(const wchar_t *, const wchar_t *, const wchar_t *, unsigned int, uintptr_t)
{
}
#endif

BOOL use_vram_thread = FALSE;
static CRITICAL_SECTION vram_crit_sect;

#define VIDEO_REGEN *(UINT16 *)(mem + 0x44c)
#define SCR_BUF(y,x) scr_buf[(y) * scr_buf_size.X + (x)]

void change_console_size(int width, int height);
void clear_scr_buffer(WORD attr);

static UINT32 vram_length = 0;
static UINT32 vram_last_length = 0;
static COORD vram_coord;

static int is_kanji = 0;
static int is_esc = 0;
static unsigned int src_int_num = 0;
static bool alt_buffer = false;

char temp_file_path[MAX_PATH];
bool temp_file_created = false;

bool ignore_illegal_insn = false;
bool limit_max_memory = false;
bool no_windows = false;
bool stay_busy = false;
bool support_ems = false;
#ifdef SUPPORT_XMS
bool support_xms = false;
#endif
int sio_port_number[4] = {0, 0, 0, 0};
bool sio_dsr_flow_ctrl = false;
bool sio_cts_flow_ctrl = false;
bool ansi_sys = true;
bool box_line = false;
bool glyph_char = false;
bool is_dbcs_cp = false;
bool hide_cursor = false;

char devices_to_load[MAX_PATH]= {0};

// -dpmi: a DPMI host (HDPMI32.EXE by default) is started first and goes
// resident; the command starts when it has terminated and stayed resident
bool load_dpmi_host = false;
char dpmi_host_path[MAX_PATH] = {0};	// host file; empty = HDPMI32.EXE
char dpmi_host_opt[128] = {0};		// its options; empty = the default ones
int dpmi_host_psp = 0;			// PSP of the host while it starts
char dpmi_command[MAX_PATH] = {0};	// the command, started after the host
UINT8 dpmi_command_param[56 + 128];	// its param block, FCBs and command tail
#if defined(HAS_I286) || defined(HAS_I386)
void msdos_start_dpmi_command(int ret);
#endif

#define UPDATE_OPS 16384
#define REQUEST_HARDWRE_UPDATE() { \
	update_ops = UPDATE_OPS - 1; \
}
unsigned update_ops = 0;
unsigned idle_ops = 0;

HANDLE hConOut = NULL;
HANDLE hConIn = NULL;

void InputSleep(DWORD ms)
{
	DWORD ret = WAIT_TIMEOUT;
	if(hConIn == INVALID_HANDLE_VALUE) {
		Sleep(ms);
	} else {
		ret = WaitForSingleObject(hConIn, ms);
	}
	if(ret == WAIT_OBJECT_0) REQUEST_HARDWRE_UPDATE();
}

#ifdef _MSC_VC6
inline void __cpuid(int cpu_info[4], int function_id)
{
	unsigned int _eax = 0, _ebx = 0, _ecx = 0, _edx = 0;
	_asm {
		mov eax, function_id;
		cpuid;
		mov _eax, eax;
		mov _ebx, ebx;
		mov _ecx, ecx;
		mov _edx, edx;
	}
	cpu_info[0] = _eax;
	cpu_info[1] = _ebx;
	cpu_info[2] = _ecx;
	cpu_info[3] = _edx;
}
inline unsigned __int64 __rdtsc()
{
	unsigned __int64 val = 0;
	_asm {
		rdtsc;
		mov DWORD PTR val, eax;
		mov DWORD PTR [val + 4], edx;
	}
	return val;
}
#define _mm_pause() { __asm {_emit 0xf3}; __asm {_emit 0x90} }
#endif

static int cpuid_result = -1;

void cpuid_catch(int signal)
{
	cpuid_result = 0;
}

inline BOOL is_sse2_ready()
{
	int cpu_info[4];
	
	if(cpuid_result == -1) {
		signal(SIGILL, cpuid_catch);
		while(1) {
			__cpuid(cpu_info, 0);
			if(!cpuid_result) {
				break;
			}
			if(cpu_info[0] >= 1){
				__cpuid(cpu_info, 1);
				if(!cpuid_result) {
					break;
				}
				if(cpu_info[3] & (1 << 26)) {
					cpuid_result = 1;
					break;
				}
			}
			break;
		}
		signal(SIGILL, SIG_DFL);
	}
	return(cpuid_result == 1);
}

inline void maybe_idle()
{
	// if it appears to be in a tight loop, assume waiting for input
	// allow for one updated video character, for a spinning cursor
	if(!stay_busy && !cursor_moved_no_idle && idle_ops < 1024 && vram_length <= 1) {
		if(is_sse2_ready()) {
			_mm_pause();	// SSE2 pause
		}
		InputSleep(10);
	}
	idle_ops = 0;
	cursor_moved_no_idle = false;
}

inline void enter_input_lock()
{
	if(use_service_thread) {
		EnterCriticalSection(&input_crit_sect);
	}
}

inline void leave_input_lock()
{
	if(use_service_thread) {
		LeaveCriticalSection(&input_crit_sect);
	}
}

inline void enter_key_buf_lock()
{
	if(use_service_thread) {
		EnterCriticalSection(&key_buf_crit_sect);
	}
}

inline void leave_key_buf_lock()
{
	if(use_service_thread) {
		LeaveCriticalSection(&key_buf_crit_sect);
	}
}

inline void enter_putch_lock()
{
	if(use_service_thread) {
		EnterCriticalSection(&putch_crit_sect);
	}
}

inline void leave_putch_lock()
{
	if(use_service_thread) {
		LeaveCriticalSection(&putch_crit_sect);
	}
}

inline void enter_vram_lock()
{
	if(use_vram_thread) {
		EnterCriticalSection(&vram_crit_sect);
	}
}

inline void leave_vram_lock()
{
	if(use_vram_thread) {
		LeaveCriticalSection(&vram_crit_sect);
	}
}

/* ----------------------------------------------------------------------------
	cpu
---------------------------------------------------------------------------- */

// flag to exit MS-DOS Player
// this is set when the first process is terminated and jump to FFFF:0000 HALT
#define REQ_EXIT	1
// flag to request system call
#define REQ_SYSCALL	2
// flag to request VDDUnSimulate16
#define REQ_UNSIM16	4

unsigned msdos_stat = 0;
unsigned msdos_int_num;

#define msdos_exit	(msdos_stat & REQ_EXIT)

#ifdef USE_DEBUGGER
cpu_trace_t cpu_trace[MAX_CPU_TRACE] = {0};
int cpu_trace_ptr = 0;
UINT32 prev_trace_pc = -1;

void add_cpu_trace(UINT32 pc, UINT16 cs, UINT32 eip, BOOL op32)
{
	if(prev_trace_pc != pc) {
		cpu_trace[cpu_trace_ptr].pc = prev_trace_pc = pc;
		cpu_trace[cpu_trace_ptr].cs = cs;
		cpu_trace[cpu_trace_ptr].eip = eip;
		cpu_trace[cpu_trace_ptr].op32 = op32;
		cpu_trace_ptr = (cpu_trace_ptr + 1) & (MAX_CPU_TRACE - 1);
	}
}

bool in_iret_table(int num)
{
	// check if interrupt vector aims iret in the table
	for(int i = 0; i < 256; i++) {
		if(*(UINT16 *)(mem + 4 * num + 0) == ((num <= 0x3f || (num >= 0x70 && num <= 0x77)) ? (IRET_SIZE + 5 * num) : num) &&
		   *(UINT16 *)(mem + 4 * num + 2) == (IRET_TOP >> 4)) {
			return true;
		}
	}
	return false;
}
#endif

#ifdef LITTLEENDIAN
#undef LITTLEENDIAN
#endif

#if defined(HAS_IA32)
	UINT32 msdos_int6h_eip;
	#include "np21_i386.cpp"
#elif defined(HAS_I386)
	UINT32 msdos_int6h_eip;
	#include "mame_i386.cpp"
#else
	UINT32 msdos_int6h_pc;
	#include "mame_i286.cpp"
#endif
int cpu_type = 0, cpu_step = 0;

extern "C" {
#include "wcwidth.c"
}

/* ----------------------------------------------------------------------------
	memory accessors
---------------------------------------------------------------------------- */

UINT8 *get_mem_ptr(UINT32 byteaddress, UINT32 size)
{
#if !defined(USE_DEBUGGER)
	UINT64 endaddress = (UINT64)byteaddress + size - 1;
	if((byteaddress >= MEMORY_TOP && endaddress < MEMORY_END) || (byteaddress >= 0x100000 && endaddress < MAX_MEM)) {
		return mem + byteaddress;
	}
#endif
	return NULL;
}

#ifdef USE_DEBUGGER
static void check_bp(UINT32 address, break_point_t *bp, int size)
{
	if(now_debugging && !now_suspended) {
		for(int i = 0; i < MAX_BREAK_POINTS; i++) {
			if(bp->table[i].status == 1) {
				if((address >= bp->table[i].addr) && (address < (bp->table[i].addr + size))) {
					bp->hit = i + 1;
					now_suspended = true;
					break;
				}
			}
		}
	}
}
#else
#define check_bp(x,y,z)
#endif

#ifdef SUPPORT_VDD
static BYTE *get_virtual_memory(UINT32 byteaddress)
{
	vdd_mem_t *hook = vdd_mem + (byteaddress >> 12);
	if(hook->hvdd) {
		if(!hook->mem) {
			hook->mem = (BYTE *)VirtualAlloc(NULL, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		}
		if(hook->mem) {
			return (hook->mem + (byteaddress & 0xfff));
		}
	}
	return NULL;
}
#endif

void vram_flush();

// read accessors
UINT32 read_byte(UINT32 byteaddress)
{
	UINT8 ret;
	check_bp(byteaddress, &rd_break_point, 1);
	if(byteaddress < MAX_MEM) {
		ret = mem[byteaddress];
	} else if((ADDR_MASK == 0xffffffff) && (byteaddress >= 0xffff8000)) {
		ret = mem[byteaddress &= 0xfffff];
#ifdef SUPPORT_VDD
	} else if(vdd_mem) {
		// call VirtualAlloc automatically instead of page-fault handler
		UINT8 *ptr = get_virtual_memory(byteaddress);
		if(ptr) return *ptr;
		ret = 0xff;
#endif
	} else {
		ret = 0xff;
	}
	return ret;
}

UINT32 read_word(UINT32 byteaddress)
{
	UINT16 ret;
	check_bp(byteaddress, &rd_break_point, 2);
	if(byteaddress < MAX_MEM - 1) {
		if(byteaddress == 0x41c) {
			// pointer to first free slot in keyboard buffer
			if(pcbios_is_key_buffer_empty()) {
				maybe_idle();
			}
		}
		ret = *(UINT16 *)(mem + byteaddress);
	} else if(byteaddress == MAX_MEM - 1) {
		ret = mem[byteaddress] | 0xff00;
	} else if((ADDR_MASK == 0xffffffff) && (byteaddress >= 0xffff8000)) {
		ret = *(UINT16 *)(mem + (byteaddress & 0xfffff));
#ifdef SUPPORT_VDD
	} else if(vdd_mem) {
		// call VirtualAlloc automatically instead of page-fault handler
		UINT16 *ptr = (UINT16 *)get_virtual_memory(byteaddress);
		if(ptr) return *ptr;
		ret = 0xffff;
#endif
	} else {
		ret = 0xffff;
	}
	return ret;
}

UINT32 read_dword(UINT32 byteaddress)
{
	UINT32 ret;
	check_bp(byteaddress, &rd_break_point, 4);
	if(byteaddress < MAX_MEM - 3) {
		ret = *(UINT32 *)(mem + byteaddress);
	} else if((ADDR_MASK == 0xffffffff) && (byteaddress >= 0xffff8000)) {
		ret = *(UINT32 *)(mem + (byteaddress & 0xfffff));
	} else if(byteaddress & ~3) {
		ret = read_word(byteaddress + 2) << 16 | read_word(byteaddress);
	} else {
		ret = 0xffffffff;
	}
	return ret;
}

// write accessors

#if 1
static const CHAR box_drawings_char[][2] = {
	/*0x00*/ {  0,   0},
	/*0x01*/ {'+', 'l'},	// BOX DRAWINGS DOUBLE DOWN AND RIGHT
	/*0x02*/ {'+', 'k'},	// BOX DRAWINGS DOUBLE DOWN AND LEFT
	/*0x03*/ {'+', 'm'},	// BOX DRAWINGS DOUBLE UP AND RIGHT
	/*0x04*/ {'+', 'j'},	// BOX DRAWINGS DOUBLE UP AND LEFT
	/*0x05*/ {'|', 'x'},	// BOX DRAWINGS DOUBLE VERTICAL
	/*0x06*/ {'-', 'q'},	// BOX DRAWINGS DOUBLE HORIZONTAL
	/*0x07*/ {  0,   0},
	/*0x08*/ {  0,   0},
	/*0x09*/ {  0,   0},
	/*0x0A*/ {  0,   0},
	/*0x0B*/ {  0,   0},
	/*0x0C*/ {  0,   0},
	/*0x0D*/ {  0,   0},
	/*0x0E*/ {  0,   0},
	/*0x0F*/ {  0,   0},
	/*0x10*/ {'+', 'n'},	// BOX DRAWINGS DOUBLE VERTICAL AND HORIZONTAL
	/*0x11*/ {  0,   0},
	/*0x12*/ {  0,   0},
	/*0x13*/ {  0,   0},
	/*0x14*/ {  0,   0},
	/*0x15*/ {'-', 'v'},	// BOX DRAWINGS DOUBLE UP AND HORIZONTAL
	/*0x16*/ {'-', 'w'},	// BOX DRAWINGS DOUBLE DOWN AND HORIZONTAL
	/*0x17*/ {'|', 'u'},	// BOX DRAWINGS DOUBLE VERTICAL AND LEFT
	/*0x18*/ {  0,   0},
	/*0x19*/ {'|', 't'},	// BOX DRAWINGS DOUBLE VERTICAL AND RIGHT
};

static const WCHAR glyph_chars[] = {
	/*0x00*/ 0,
	/*0x01*/ 0x263a,	//WHITE SMILING FACE
	/*0x02*/ 0x263b,	//BLACK SMILING FACE
	/*0x03*/ 0x2665,	//BLACK HEART SUIT
	/*0x04*/ 0x2666,	//BLACK DIAMOND SUIT
	/*0x05*/ 0x2663,	//BLACK CLUB SUIT
	/*0x06*/ 0x2660,	//BLACK SPADE SUIT
	/*0x07*/ 0x2022,	//BULLET
	/*0x08*/ 0x25d8,	//INVERSE BULLET
	/*0x09*/ 0x25cb,	//WHITE CIRCLE
	/*0x0a*/ 0x25d9,	//INVERSE WHITE CIRCLE
	/*0x0b*/ 0x2642,	//MALE SIGN
	/*0x0c*/ 0x2640,	//FEMALE SIGN
	/*0x0d*/ 0x266a,	//EIGHTH NOTE
	/*0x0e*/ 0x266b,	//BEAMED EIGHTH NOTES
	/*0x0f*/ 0x263c,	//WHITE SUN WITH RAYS
	/*0x10*/ 0x25ba,	//BLACK RIGHT-POINTING POINTER
	/*0x11*/ 0x25c4,	//BLACK LEFT-POINTING POINTER
	/*0x12*/ 0x2195,	//UP DOWN ARROW
	/*0x13*/ 0x203c,	//DOUBLE EXCLAMATION MARK
	/*0x14*/ 0x00b6,	//PILCROW SIGN
	/*0x15*/ 0x00a7,	//SECTION SIGN
	/*0x16*/ 0x25ac,	//BLACK RECTANGLE
	/*0x17*/ 0x21a8,	//UP DOWN ARROW WITH BASE
	/*0x18*/ 0x2191,	//UPWARDS ARROW
	/*0x19*/ 0x2193,	//DOWNWARDS ARROW
	/*0x1a*/ 0x2192,	//RIGHTWARDS ARROW
	/*0x1b*/ 0x2190,	//LEFTWARDS ARROW
	/*0x1c*/ 0x221f,	//RIGHT ANGLE
	/*0x1d*/ 0x2194,	//LEFT RIGHT ARROW
	/*0x1e*/ 0x25b2,	//BLACK UP-POINTING TRIANGLE
	/*0x1f*/ 0x25bc,	//BLACK DOWN-POINTING TRIANGLE
};

static const WCHAR box_chars_ucs[] = {
	/*0x00*/ 0,
	/*0x01*/ 0x2554,	//BOX DRAWINGS DOUBLE DOWN AND RIGHT
	/*0x02*/ 0x2557,	//BOX DRAWINGS DOUBLE DOWN AND LEFT
	/*0x03*/ 0x255a,	//BOX DRAWINGS DOUBLE UP AND RIGHT
	/*0x04*/ 0x255d,	//BOX DRAWINGS DOUBLE UP AND LEFT
	/*0x05*/ 0x2551,	//BOX DRAWINGS DOUBLE VERTICAL
	/*0x06*/ 0x2550,	//BOX DRAWINGS DOUBLE HORIZONTAL
	/*0x07*/ 0x2193,	//DOWNWARDS ARROW
	/*0x08*/ 0,
	/*0x09*/ 0x25cb,	//WHITE CIRCLE
	/*0x0a*/ 0,
	/*0x0b*/ 0x2612,	//BALLOT BOX WITH X
	/*0x0c*/ 0,
	/*0x0d*/ 0,
	/*0x0e*/ 0x25a0,	//BLACK SQUARE
	/*0x0f*/ 0x263c,	//WHITE SUN WITH RAYS
	/*0x10*/ 0x256c,	//BOX DRAWINGS DOUBLE VERTICAL AND HORIZONTAL
	/*0x11*/ 0,
	/*0x12*/ 0x2195,	//UP DOWN ARROW
	/*0x13*/ 0,
	/*0x14*/ 0x2593,	//DARK SHADE
	/*0x15*/ 0x2569,	//BOX DRAWINGS DOUBLE UP AND HORIZONTAL
	/*0x16*/ 0x2566,	//BOX DRAWINGS DOUBLE DOWN AND HORIZONTAL
	/*0x17*/ 0x2563,	//BOX DRAWINGS DOUBLE VERTICAL AND LEFT
	/*0x18*/ 0,
	/*0x19*/ 0x2560,	//BOX DRAWINGS DOUBLE VERTICAL AND RIGHT
	/*0x1a*/ 0x2591,	//LIGHT SHADE
	/*0x1b*/ 0x21b5,	//DOWNWARDS ARROW WITH CORNER LEFTWARDS
	/*0x1c*/ 0x2191,	//UPWARDS ARROW
	/*0x1d*/ 0x007c,	//VERTICAL LINE
	/*0x1e*/ 0x2192,	//RIGHTWARDS ARROW
	/*0x1f*/ 0x2190,	//LEFTWARDS ARROW
};

COORD shift_coord(COORD origin, DWORD pos)
{
	COORD co;
	
	co.X = origin.X + pos;
	co.Y = origin.Y;
	
	while(co.X >= scr_width) {
		co.X -= scr_width;
		co.Y += 1;
	}
	return co;
}

void set_console_attr(HANDLE hout, WORD attr)
{
	char buf[8];
	int len, n;
	bool blink = (mem[0x465] & 0x20) != 0;

	WriteConsoleA(hout, "\x1b[m", 3, NULL, NULL);
	if(mem[0x449] == 0x07) {
		if((attr & 7) == 1) { // underline
			WriteConsoleA(hout, "\x1b[4m", 4, NULL, NULL);
		}
		if(attr & 0x80) { // blink
			WriteConsoleA(hout, "\x1b[5m", 4, NULL, NULL);
		}
		n = 30;
		if((attr & 0x77) && !((attr & 0x77) == 0x70)) n += 7;
		if(attr & FOREGROUND_INTENSITY) n += 60;
		len = sprintf(buf, "\x1b[%dm", n);
		WriteConsoleA(hout, buf, len, NULL, NULL);

		n = 40;
		if(!(attr & 7) && ((attr & 0x70) == 0x70)) n += 7;
		len = sprintf(buf, "\x1b[%dm", n);
		WriteConsoleA(hout, buf, len, NULL, NULL);
		return;
	}

	n = 30;
	if(attr & FOREGROUND_BLUE)  n += 4;
	if(attr & FOREGROUND_GREEN) n += 2;
	if(attr & FOREGROUND_RED)   n += 1;
	if(attr & FOREGROUND_INTENSITY) n += 60;
	len = sprintf(buf, "\x1b[%dm", n);
	WriteConsoleA(hout, buf, len, NULL, NULL);

	n = 40;
	if(attr & BACKGROUND_BLUE)  n += 4;
	if(attr & BACKGROUND_GREEN) n += 2;
	if(attr & BACKGROUND_RED)   n += 1;
	if((attr & BACKGROUND_INTENSITY) && !blink) n += 60;
	len = sprintf(buf, "\x1b[%dm", n);
	WriteConsoleA(hout, buf, len, NULL, NULL);

	if((attr & 0x80) && blink) { // blink
		WriteConsoleA(hout, "\x1b[5m", 4, NULL, NULL);
	}
}

void write_line_with_attrs(HANDLE hout, LPCSTR chrs, LPWORD attrs, DWORD len)
{
	WORD attr = attrs[0];
	int start = 0, slen = 0, apos = 0;
	WCHAR *wchar = (WCHAR *)HeapAlloc(GetProcessHeap(), 0, len * 4);
	int wcharlen = MultiByteToWideChar(code_page_to_win32(active_code_page), 0, chrs, len, wchar, len);
	for(int i = 0; i < wcharlen; i++) {
		if(attr != attrs[apos]) {
			set_console_attr(hout, attr);
			WriteConsoleW(hout, wchar + start, slen, NULL, NULL);
			attr = attrs[apos];
			slen = 0;
			start = i;
		}
		// add space after ambiguous width chars in cjk codepages
		if(is_dbcs_cp && get_ambiguous(wchar[i])) {
			memmove(wchar + i + 2, wchar + i + 1, (wcharlen - i - 1) * 2);
			wchar[i + 1] = 0x20;
			wcharlen++;
		}
		if(glyph_char) {
			if(wchar[i] <= 0x1f) {
				wchar[i] = glyph_chars[wchar[i]];
			} else if(wchar[i] == 0x7f) {
				wchar[i] = 0x2302; // HOUSE
			}
		} else if(box_line && (wchar[i] <= 0x1f)) {
			wchar[i] = box_chars_ucs[wchar[i]];
		}
		if(!wchar[i]) {
			wchar[i] = 0x20;
		}
		apos += mk_wcwidth(wchar[i]);
		slen++;
	}
	set_console_attr(hout, attr);
	WriteConsoleW(hout, wchar + start, slen, NULL, NULL);
	HeapFree(GetProcessHeap(), 0, wchar);
	return;
}

void MyWriteConsoleOutputCharAttrA(HANDLE hConsoleOutput, LPCSTR lpCharacter, LPWORD attributes, DWORD nLength, COORD dwWriteCoord)
{
	if(use_vt) {
		char buf[20];
		int len, x = dwWriteCoord.X + 1, y = dwWriteCoord.Y + 1;
		len = sprintf(buf, "\x1b" "7\x1b[%d;%dH", y, x);
		WriteConsoleA(hConsoleOutput, buf, len, NULL, NULL);
		if((nLength + x - 1) <= scr_width) {
			write_line_with_attrs(hConsoleOutput, lpCharacter, attributes, nLength);
		} else {
			DWORD pos = 0;
			if(x > 1) {
				write_line_with_attrs(hConsoleOutput, lpCharacter, attributes, scr_width - x + 1);
				y++;
				nLength -= scr_width - x + 1;
				pos += scr_width - x + 1;
			}
			while(nLength > scr_width) {
				len = sprintf(buf, "\x1b[%d;1H", y);
				WriteConsoleA(hConsoleOutput, buf, len, NULL, NULL);
				write_line_with_attrs(hConsoleOutput, lpCharacter + pos, attributes + pos, scr_width);
				y++;
				nLength -= scr_width;
				pos += scr_width;
			}
			if(nLength) {
				len = sprintf(buf, "\x1b[%d;1H", y);
				WriteConsoleA(hConsoleOutput, buf, len, NULL, NULL);
				write_line_with_attrs(hConsoleOutput, lpCharacter + pos, attributes + pos, nLength);
			}				
		}
		WriteConsoleA(hConsoleOutput, "\x1b" "8", 2, NULL, NULL);
		return;
	}

	static const char esc_in[] = "\x1b(0";
	static const char esc_out[] = "\x1b(B";
#if 0
	// try to draw box line using vt terminal mode
	static int vt_mode_enable = -1;
#else
	static int vt_mode_enable = 0;
#endif
	BOOL vt_mode = FALSE;
	DWORD dwMode = -1;	DWORD written = 0;
	DWORD written_tmp = 0;
	WCHAR wchar[80 * 25];
	BOOL res = TRUE;
	
	if(box_line) {
		for(DWORD pos = 0, start_pos = 0; pos < nLength && res; pos++) {
			COORD dwCoord = shift_coord(dwWriteCoord, start_pos);
			CHAR code = lpCharacter[pos], replace;
			if(code >= 0x01 && code <= 0x19 && (replace = box_drawings_char[(int)code][vt_mode_enable == 1 ? 1 : 0]) != 0) {
				if(pos > start_pos) {
					if(vt_mode) {
						WriteConsoleA(hConsoleOutput, esc_out, 3, &written_tmp, NULL);
						if((dwMode & ENABLE_PROCESSED_OUTPUT) == 0 || (dwMode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0) {
							SetConsoleMode(hConsoleOutput, dwMode);
						}
						vt_mode = FALSE;
					}
					if((res = WriteConsoleOutputCharacterA(hConsoleOutput, lpCharacter + start_pos, pos - start_pos, dwCoord, &written_tmp)) != 0) {
						written += written_tmp;
					}
				}
				if(res) {
					if(!vt_mode && vt_mode_enable != 0) {
						if(is_win10_or_later) {
							if(dwMode == (DWORD)-1) {
								GetConsoleMode(hConsoleOutput, &dwMode);
							}
							if((dwMode & ENABLE_PROCESSED_OUTPUT) == 0 || (dwMode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0) {
								if(SetConsoleMode(hConsoleOutput, dwMode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING)) {
									if(vt_mode_enable == -1) {
										replace = box_drawings_char[(int)code][1];
										vt_mode_enable = 1;
									}
								} else {
									vt_mode_enable = 0;
								}
							} else {
								if(vt_mode_enable == -1) {
									replace = box_drawings_char[(int)code][1];
									vt_mode_enable = 1;
								}
							}
						} else {
							vt_mode_enable = 0;
						}
						if(vt_mode_enable == 1) {
							WriteConsoleA(hConsoleOutput, esc_in, 3, &written_tmp, NULL);
							vt_mode = TRUE;
						}
					}
					if(vt_mode) {
						if((res = SetConsoleCursorPosition(hConsoleOutput, dwCoord)) != 0) {
							res = WriteConsoleA(hConsoleOutput, &replace, 1, &written_tmp, NULL);
						}
					} else {
						res = WriteConsoleOutputCharacterA(hConsoleOutput, &replace, 1, dwCoord, &written_tmp);
					}
					if(res) {
						written += written_tmp;
					}
				}
				start_pos = pos + 1;
			} else if(pos == nLength - 1) {
				if(pos > start_pos) {
					if(vt_mode) {
						WriteConsoleA(hConsoleOutput, esc_out, 3, &written_tmp, NULL);
						if((dwMode & ENABLE_PROCESSED_OUTPUT) == 0 || (dwMode & ENABLE_VIRTUAL_TERMINAL_PROCESSING) == 0) {
							SetConsoleMode(hConsoleOutput, dwMode);
						}
						vt_mode = FALSE;
					}
					if((res = WriteConsoleOutputCharacterA(hConsoleOutput, lpCharacter + start_pos, pos - start_pos + 1, dwCoord, &written_tmp)) != 0) {
						written += written_tmp;
					}
				}
			}
		}
	} else if(active_code_page == 437) {
		for(DWORD pos = 0; pos < nLength && res; pos += array_length(wchar)) {
			DWORD nLen = min(nLength - pos, array_length(wchar));
			MultiByteToWideChar(active_code_page, MB_USEGLYPHCHARS, lpCharacter + pos, nLen, wchar, array_length(wchar));
			if((res = WriteConsoleOutputCharacterW(hConsoleOutput, wchar, nLen, shift_coord(dwWriteCoord, pos), &written_tmp)) != 0) {
				written += written_tmp;
			}
		}
	} else {
		WriteConsoleOutputCharacterA(hConsoleOutput, lpCharacter, nLength, dwWriteCoord, &written);
	}		
	if(attributes) {
		WriteConsoleOutputAttribute(hConsoleOutput, attributes, nLength, dwWriteCoord, &written);
	}
}

BOOL MyWriteConsoleOutputA(HANDLE hConsoleOutput, const CHAR_INFO *lpBuffer, COORD dwBufferSize, COORD dwBufferCoord, PSMALL_RECT lpWriteRegion)
{
	if(use_vt) {
		if(lpWriteRegion->Right >= scr_width) {
			lpWriteRegion->Right = scr_width - 1;
		}
		if(lpWriteRegion->Bottom >= scr_height) {
			lpWriteRegion->Bottom = scr_height - 1;
		}
		if((lpWriteRegion->Left >= lpWriteRegion->Right) || (lpWriteRegion->Top >= lpWriteRegion->Bottom)) {
			return TRUE;
		}
		int width = lpWriteRegion->Right - lpWriteRegion->Left + 1;
		int height = lpWriteRegion->Bottom - lpWriteRegion->Top + 1;
		if(width > (dwBufferSize.X - dwBufferCoord.X)) {
			width = dwBufferSize.X - dwBufferCoord.X;
		}
		if(height > (dwBufferSize.Y - dwBufferCoord.Y)) {
			height = dwBufferSize.Y - dwBufferCoord.Y;
		}
		char *chr = (char *)HeapAlloc(GetProcessHeap(), 0, width);
		WORD *attr = (WORD *)HeapAlloc(GetProcessHeap(), 0, width * 2);
		int pos = dwBufferCoord.Y * dwBufferSize.X + dwBufferCoord.X;
		COORD coord;
		coord.X = lpWriteRegion->Left;
		coord.Y = lpWriteRegion->Top;
		for(int y = 0; y < height; y++) {
			for(int x = 0; x < width; x++) {
				chr[x] = lpBuffer[pos + x].Char.AsciiChar;
				attr[x] = lpBuffer[pos + x].Attributes;
			}
			MyWriteConsoleOutputCharAttrA(hConsoleOutput, chr, attr, width, coord);
			pos += dwBufferSize.X;
			coord.Y++;
		}
		HeapFree(GetProcessHeap(), 0, chr);
		HeapFree(GetProcessHeap(), 0, attr);
		lpWriteRegion->Right = lpWriteRegion->Left + width;
		lpWriteRegion->Bottom = lpWriteRegion->Top + height;
	} else {
		return WriteConsoleOutputA(hConsoleOutput, lpBuffer, dwBufferSize, dwBufferCoord, lpWriteRegion);
	}
	return TRUE;
}

BOOL MySetConsoleCursorPosition(HANDLE hConsoleOutput, COORD dwCursorPosition)
{
	if(use_vt) {
		char buf[20];
		int len = sprintf(buf, "\x1b[%d;%dH", dwCursorPosition.Y + 1, dwCursorPosition.X + 1);
		return WriteConsoleA(hConsoleOutput, buf, len, NULL, NULL);
	} else {
		return SetConsoleCursorPosition(hConsoleOutput, dwCursorPosition);
	}
}

BOOL MySetConsoleTitleA(LPCSTR lpConsoleTitle)
{
	if(use_vt) {
		WriteConsoleA(hConOut, "\x1b];", 3, NULL, NULL);
		WriteConsoleA(hConOut, lpConsoleTitle, strlen(lpConsoleTitle), NULL, NULL);
		WriteConsoleA(hConOut, "\x07", 1, NULL, NULL);
	} else {
		return SetConsoleTitleA(lpConsoleTitle);
	}
	return TRUE;
}

BOOL MySetConsoleTextAttribute(HANDLE hConsoleOutput, WORD wAttributes)
{
	if(use_vt) {
		set_console_attr(hConsoleOutput, wAttributes);
	} else {
		return SetConsoleTextAttribute(hConsoleOutput, wAttributes);
	}
	return TRUE;
}

void read_cursor_pos(HANDLE hStdout, HANDLE hStdin, COORD *pos)
{
	DWORD count, mode;
	INPUT_RECORD ir;
	bool esc_found = false;
	char buf[20] = {0};
	int bpos = 0;
	pos->X = 1;
	pos->Y = 1;

	GetConsoleMode(hStdin, &mode);
	SetConsoleMode(hStdin, mode | ENABLE_VIRTUAL_TERMINAL_INPUT);
	
	WriteConsoleA(hStdout, "\x1b[6n", 4, NULL, NULL);
	while(ReadConsoleInputA(hStdin, &ir, 1, &count)) {
		if(ir.EventType != KEY_EVENT) {
			continue;
		}
		if(esc_found) {
			buf[bpos] = ir.Event.KeyEvent.uChar.AsciiChar;
			if(buf[bpos] == 'R') {
				break;
			}
			bpos++;
		}
		else if(ir.Event.KeyEvent.uChar.AsciiChar == 0x1b) {
			esc_found = true;
		}
	}
	buf[bpos + 1] = 0;
	if(strstr(buf, ";;")) { // work around bug in win11 conhost
		ReadConsoleInputA(hStdin, &ir, 1, &count);
		int len = bpos >> 1;
		int i;
		for(i = 0; i < len; i++) {
			buf[i] = buf[(i + 1) << 1];
		}
		buf[i] = 'R';
		buf[i + 1] = 0;
	}
	sscanf(buf, "[%hd;%hdR", &pos->Y, &pos->X);
	SetConsoleMode(hStdin, mode);
}

bool update_console_input();
BOOL MyGetConsoleScreenBufferInfo(HANDLE hConsoleOutput, PCONSOLE_SCREEN_BUFFER_INFO lpConsoleScreenBufferInfo)
{
	if(use_vt) {
		lpConsoleScreenBufferInfo->srWindow.Left = 0;
		lpConsoleScreenBufferInfo->srWindow.Top = 0;
		lpConsoleScreenBufferInfo->wAttributes = 7;
		if(hConIn == INVALID_HANDLE_VALUE) {
			lpConsoleScreenBufferInfo->srWindow.Right = 79;
			lpConsoleScreenBufferInfo->srWindow.Bottom = 24;
			lpConsoleScreenBufferInfo->dwCursorPosition.X = 0;
			lpConsoleScreenBufferInfo->dwCursorPosition.Y = 0;
			lpConsoleScreenBufferInfo->dwSize.X = 80;
			lpConsoleScreenBufferInfo->dwSize.Y = 25;
			return TRUE;
		}
		enter_input_lock();
		COORD maxsize = {9998,9998};
		DWORD mode, events;
		BOOL ret;
		GetConsoleMode(hConIn, &mode);
		SetConsoleMode(hConIn, mode & ~ENABLE_MOUSE_INPUT);
		do {
			update_console_input();
			ret = GetNumberOfConsoleInputEvents(hConIn, &events);
		} while(ret && events);
		read_cursor_pos(hConsoleOutput, hConIn, &lpConsoleScreenBufferInfo->dwCursorPosition);
		MySetConsoleCursorPosition(hConsoleOutput, maxsize);
		read_cursor_pos(hConsoleOutput, hConIn, &lpConsoleScreenBufferInfo->dwSize);
		lpConsoleScreenBufferInfo->dwCursorPosition.X--;
		lpConsoleScreenBufferInfo->dwCursorPosition.Y--;
		MySetConsoleCursorPosition(hConsoleOutput, lpConsoleScreenBufferInfo->dwCursorPosition);
		lpConsoleScreenBufferInfo->srWindow.Right = lpConsoleScreenBufferInfo->dwSize.X - 1;
		lpConsoleScreenBufferInfo->srWindow.Bottom = lpConsoleScreenBufferInfo->dwSize.Y - 1;
		SetConsoleMode(hConIn, mode);
		leave_input_lock();
	} else {
		return GetConsoleScreenBufferInfo(hConsoleOutput, lpConsoleScreenBufferInfo);
	}
	return TRUE;
}

BOOL MyReadConsoleOutputA(HANDLE hConsoleOutput, CHAR_INFO *lpBuffer, COORD dwBufferSize, COORD dwBufferCoord, PSMALL_RECT lpReadRegion)
{
	if(use_vt) {
		if(lpReadRegion->Right >= scr_width) {
			lpReadRegion->Right = scr_width - 1;
		}
		if(lpReadRegion->Bottom >= scr_height) {
			lpReadRegion->Bottom = scr_height - 1;
		}
		if((lpReadRegion->Left >= lpReadRegion->Right) || (lpReadRegion->Top >= lpReadRegion->Bottom)) {
			return TRUE;
		}
		int width = lpReadRegion->Right - lpReadRegion->Left + 1;
		int height = lpReadRegion->Bottom - lpReadRegion->Top + 1;
		if(width > (dwBufferSize.X - dwBufferCoord.X)) {
			width = dwBufferSize.X - dwBufferCoord.X;
		}
		if(height > (dwBufferSize.Y - dwBufferCoord.Y)) {
			height = dwBufferSize.Y - dwBufferCoord.Y;
		}

		int dest_pos = dwBufferCoord.Y * dwBufferSize.X + dwBufferCoord.X;
		for(int y = 0; y < height; y++) {
			int src_y = lpReadRegion->Top + y;
			for(int x = 0; x < width; x++) {
				int src_x = lpReadRegion->Left + x;
				int src_pos = src_y * scr_width + src_x;
				lpBuffer[dest_pos + x].Char.AsciiChar = scr_char[src_pos];
				lpBuffer[dest_pos + x].Attributes = scr_attr[src_pos];
			}
			dest_pos += dwBufferSize.X;
		}
		lpReadRegion->Right = lpReadRegion->Left + width;
		lpReadRegion->Bottom = lpReadRegion->Top + height;
	} else {
		return ReadConsoleOutputA(hConsoleOutput, lpBuffer, dwBufferSize, dwBufferCoord, lpReadRegion);
	}
	return TRUE;
}

BOOL MyScrollScreen(HANDLE hConsoleOutput, PSMALL_RECT lpScrollRectangle, INT iLines, WORD attribute)
{
	if (!iLines) iLines = scr_height;
	if (use_vt) {
		if (!alt_buffer) return TRUE;  // don't try to scroll if we arn't in the alt buffer since the back buffer contents aren't valid

		char buf[64];
		int len;
		int top = lpScrollRectangle->Top;
		int bottom = lpScrollRectangle->Bottom;
		int left = lpScrollRectangle->Left;
		int right = lpScrollRectangle->Right;

		if(right >= scr_width) {
			right = scr_width - 1;
		}
		if(bottom >= scr_height) {
			bottom = scr_height - 1;
		}
		if((left >= right) || (top >= bottom)) {
			return TRUE;
		}

		int width = right - left;
		int height = bottom - top;
		int lines = abs(iLines);

		len = sprintf(buf, "\x1b?69h\x1b[%d;%dr\x1b[%d;%ds", top + 1, bottom + 1, left + 1, right + 1);
		WriteConsoleA(hConsoleOutput, buf, len, NULL, NULL);

		if (iLines > 0) {
			len = sprintf(buf, "\x1b[%dL", lines);
		} else {
			len = sprintf(buf, "\x1b[%dM", lines);
		}
		WriteConsoleA(hConsoleOutput, buf, len, NULL, NULL);

		WriteConsoleA(hConsoleOutput, "\x1b[r\x1b[s\x1b?69l", 11, NULL, NULL);

		if (lines >= height) {
			for (int y = top; y <= bottom; y++) {
				for (int x = left; x <= right; x++) {
					scr_char[y * scr_width + x] = ' ';
					scr_attr[y * scr_width + x] = attribute;
				}
			}
		} else {
			if (iLines < 0) {
				for (int y = top, line = 0; y <= bottom; y++, line++) {
					if (line < lines) {
						memcpy(&scr_char[y * scr_width + left], &scr_char[(y + lines) * scr_width + left], width);
						memcpy(&scr_attr[y * scr_width + left], &scr_attr[(y + lines) * scr_width + left], width * 2);
					} else {
						for (int x = left; x <= right; x++) {
							scr_char[y * scr_width + x] = ' ';
							scr_attr[y * scr_width + x] = attribute;
						}
					}
				}
			} else {
				for (int y = bottom, line = 0; y >= top; y--, line++) {
					if (line < lines) {
						memcpy(&scr_char[y * scr_width + left], &scr_char[(y - lines) * scr_width + left], width);
						memcpy(&scr_attr[y * scr_width + left], &scr_attr[(y - lines) * scr_width + left], width * 2);
					} else {
						for (int x = left; x <= right; x++) {
							scr_char[y * scr_width + x] = ' ';
							scr_attr[y * scr_width + x] = attribute;
						}
					}
				}
			}
		}
	} else {
		COORD dest = {lpScrollRectangle->Left, (SHORT)(lpScrollRectangle->Top + (SHORT)iLines)};
		CHAR_INFO fill = {' ', attribute};
		ScrollConsoleScreenBuffer(hConsoleOutput, lpScrollRectangle, NULL, dest, &fill);
	}
}

#else
void MyWriteConsoleOutputCharAttrA(HANDLE hConsoleOutput, LPCSTR lpCharacter, LPCSTR attributes, DWORD nLength, COORD dwWriteCoord)
{
	DWORD num;
	WriteConsoleOutputCharacterA(hConsoleOutput, lpCharacter, nLength, dwWriteCoord, &num);
	WriteConsoleOutputAttribute(hConsoleOutput, scr_attr, nLength, dwWriteCoord, &num);
}

#define MyWriteConsoleOutputA WriteConsoleOutputA
#define MySetConsoleCursorPosition SetConsoleCursorPosition
#define MySetConsoleTitleA SetConsoleTitleA
#define MySetConsoleTextAttribute SetConsoleTextAttribute
#define MyGetConsoleScreenBufferInfo GetConsoleScreenBufferInfo
#endif

__int64 time_offset = 0;

void MyGetLocalTime(LPSYSTEMTIME lpSystemTime)
{
	FILETIME ftime;
	
	GetLocalTime(lpSystemTime);
	if(time_offset != 0) {
		SystemTimeToFileTime(lpSystemTime, &ftime);
		*((__int64 *)&ftime) += time_offset;
		FileTimeToSystemTime(&ftime, lpSystemTime);
	}
}

BOOL MySetLocalTime(const SYSTEMTIME *lpSystemTime)
{
	SYSTEMTIME time;
	FILETIME ftime;
	
	if(SystemTimeToFileTime(lpSystemTime, &ftime)) {
		time_offset = *((__int64 *)&ftime);
		GetLocalTime(&time);
		SystemTimeToFileTime(&time, &ftime);
		time_offset -= *((__int64 *)&ftime);
		return TRUE;
	}
	return FALSE;
}

#ifndef _WIN64
BOOL MyIsWow64Process(HANDLE hProcess, PBOOL Wow64Process)
{
	if(is_winxp_or_later) { // Windows XP SP2 or later
		HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
		if(hLibrary) {
			typedef BOOL(WINAPI *IsWow64ProcessFunction)(HANDLE, PBOOL);
			IsWow64ProcessFunction lpfnIsWow64Process = reinterpret_cast<IsWow64ProcessFunction>(::GetProcAddress(hLibrary, "IsWow64Process"));
			BOOL result = FALSE;
			if(lpfnIsWow64Process) {
				result = lpfnIsWow64Process(hProcess, Wow64Process);
			}
			return result;
		}
	}
	return FALSE;
}
#endif

void vram_flush()
{
	if(vram_length != 0) {
		EnterCriticalSection(&vram_crit_sect);
		MyWriteConsoleOutputCharAttrA(hConOut, scr_char, scr_attr, vram_length, vram_coord);
		vram_length = vram_last_length = 0;
		LeaveCriticalSection(&vram_crit_sect);
	}
}

WORD read_text_vram_byte(UINT32 offset)
{
	bool shadow = int_10h_feh_called && !int_10h_ffh_called;
	UINT32 vrambase = shadow ? shadow_buffer_top_address : text_vram_top_address;
	if(!offset || (offset > (shadow ? shadow_buffer_end_address : text_vram_end_address))) {
		return 0;
	}
	return mem[vrambase + offset];
}

int msdos_lead_byte_check(UINT8 code);

void write_text_vram(UINT32 offset, UINT8 chr, UINT8 attr)
{
	if(use_vram_thread) {
		static UINT32 first_offset, last_offset;

		EnterCriticalSection(&vram_crit_sect);
		if(vram_length != 0) {
			if(offset <= last_offset && offset >= first_offset) {
				scr_char[(offset - first_offset) >> 1] = chr;
				scr_attr[(offset - first_offset) >> 1] = attr;
				LeaveCriticalSection(&vram_crit_sect);
				return;
			}
			if(offset != last_offset + 2) {
				if(msdos_lead_byte_check(read_text_vram_byte(last_offset))) {
					write_text_vram(last_offset + 2, read_text_vram_byte(last_offset + 2), read_text_vram_byte(last_offset + 3));
				}
				vram_flush();
			}
		}
		if(vram_length == 0) {
			char lead = read_text_vram_byte(offset - 2);
			if(msdos_lead_byte_check(lead)) {
				write_text_vram(offset - 2, lead, read_text_vram_byte(offset - 1));
			} else {
				first_offset = offset;
				vram_coord.X = (offset >> 1) % scr_width;
				vram_coord.Y = (offset >> 1) / scr_width + scr_top;
			}
		}
		scr_char[vram_length] = chr;
		scr_attr[vram_length] = attr;
		vram_length++;
		last_offset = offset;
		LeaveCriticalSection(&vram_crit_sect);
	} else {
		COORD co;

		co.X = (offset >> 1) % scr_width;
		co.Y = (offset >> 1) / scr_width;
		scr_char[0] = chr;
		scr_attr[0] = attr;
		MyWriteConsoleOutputCharAttrA(hConOut, scr_char, scr_attr, 1, co);
	}
}

void write_byte(UINT32 byteaddress, UINT8 data)
{
	check_bp(byteaddress, &wr_break_point, 1);
	if(byteaddress >= MAX_MEM) {
#ifdef SUPPORT_VDD
		if(vdd_mem) {
			// call VirtualAlloc automatically instead of page-fault handler
			UINT8 *ptr = get_virtual_memory(byteaddress);
			if(ptr) *ptr = data;
		}
#endif
	} else if((byteaddress < MEMORY_END) || (byteaddress >= DUMMY_TOP)) {
		mem[byteaddress] = data;
	} else {
		if(byteaddress >= text_vram_top_address && byteaddress < text_vram_end_address) {
			if(!restore_console_size) {
				change_console_size(scr_width, scr_height);
			}
			char chr = (byteaddress & 1) ? mem[byteaddress - 1] : data;
			char attr = (byteaddress & 1) ? data : mem[byteaddress + 1];
			write_text_vram((byteaddress & ~1) - text_vram_top_address, chr, attr);
		} else if(byteaddress >= shadow_buffer_top_address && byteaddress < shadow_buffer_end_address) {
			if(int_10h_feh_called && !int_10h_ffh_called) {
				char chr = (byteaddress & 1) ? mem[byteaddress - 1] : data;
				char attr = (byteaddress & 1) ? data : mem[byteaddress + 1];
				write_text_vram((byteaddress & ~1) - shadow_buffer_top_address, chr, attr);
			}
		}
		mem[byteaddress] = data;
	}
}

void write_word(UINT32 byteaddress, UINT16 data)
{
	check_bp(byteaddress, &wr_break_point, 2);
	if(byteaddress >= MAX_MEM) {
#ifdef SUPPORT_VDD
		if(vdd_mem) {
			// call VirtualAlloc automatically instead of page-fault handler
			UINT16 *ptr = (UINT16 *)get_virtual_memory(byteaddress);
			if(ptr) *ptr = data;
		}
#endif
	} else if((byteaddress < MEMORY_END - 1) || ((byteaddress >= DUMMY_TOP) && (byteaddress < MAX_MEM - 1))) {
		if(byteaddress == cursor_position_address) {
			if(*(UINT16 *)(mem + byteaddress) != data) {
				COORD co;
				co.X = data & 0xff;
				co.Y = (data >> 8) + scr_top;
				MySetConsoleCursorPosition(hConOut, co);
				cursor_moved = false;
				cursor_moved_by_crtc = false;
			}
		}
		*(UINT16 *)(mem + byteaddress) = data;
	} else if(byteaddress & 1) { // if the bp hit above now_suspended will be true so it won't hit again in write_byte
		write_byte(byteaddress    , (data     ) & 0xff);
		write_byte(byteaddress + 1, (data >> 8) & 0xff);
	} else {
		if(byteaddress >= text_vram_top_address && byteaddress < text_vram_end_address) {
			if(!restore_console_size) {
				change_console_size(scr_width, scr_height);
			}
			write_text_vram(byteaddress - text_vram_top_address, data & 0xff, data >> 8);
		} else if(byteaddress >= shadow_buffer_top_address && byteaddress < shadow_buffer_end_address) {
			if(int_10h_feh_called && !int_10h_ffh_called) {
				write_text_vram(byteaddress - shadow_buffer_top_address, data & 0xff, data >> 8);
			}
		}
		*(UINT16 *)(mem + byteaddress) = data;
	}
}

void write_dword(UINT32 byteaddress, UINT32 data)
{
	check_bp(byteaddress, &wr_break_point, 4);
	if((byteaddress < MEMORY_END - 3) || ((byteaddress >= DUMMY_TOP) && (byteaddress < MAX_MEM - 3))) {
		*(UINT32 *)(mem + byteaddress) = data;
	} else {
		if(byteaddress & 1) {
			write_byte(byteaddress    , (data      ) & 0x00ff);
			write_word(byteaddress + 1, (data >>  8) & 0xffff);
			write_byte(byteaddress + 3, (data >> 24) & 0x00ff);
		} else {
			write_word(byteaddress    , (data      ) & 0xffff);
			write_word(byteaddress + 2, (data >> 16) & 0xffff);
		}
	}
}

/* ----------------------------------------------------------------------------
	debugger
---------------------------------------------------------------------------- */

#ifdef USE_DEBUGGER
#define TELNET_BLUE      0x0004 // text color contains blue.
#define TELNET_GREEN     0x0002 // text color contains green.
#define TELNET_RED       0x0001 // text color contains red.
#define TELNET_INTENSITY 0x0008 // text color is intensified.

int svr_socket = 0;
int cli_socket = 0;

process_t *msdos_process_info_get(UINT16 psp_seg, bool show_error);

void debugger_init()
{
	now_debugging = false;
	now_going = false;
	now_suspended = false;
	force_suspend = false;
	
	memset(&break_point, 0, sizeof(break_point_t));
	memset(&rd_break_point, 0, sizeof(break_point_t));
	memset(&wr_break_point, 0, sizeof(break_point_t));
	memset(&in_break_point, 0, sizeof(break_point_t));
	memset(&out_break_point, 0, sizeof(break_point_t));
	memset(&int_break_point, 0, sizeof(int_break_point_t));
}

void telnet_send(const char *buffer, int len)
{
	const char *ptr = buffer;
	int res;
	while(len > 0) {
		if((res = send(cli_socket, ptr, len, 0)) > 0) {
			len -= res;
			ptr += res;
		}
	}
}

void telnet_send(const char *string)
{
	char buffer[1024], *ptr;
	my_strcpy_s(buffer, sizeof(buffer), string);
	while((ptr = my_strstr(buffer, "\n")) != NULL) {
		char tmp[1024];
		*ptr = '\0';
		my_snprintf(tmp, sizeof(tmp), "%s\033E%s", buffer, ptr + 1);
		my_strcpy_s(buffer, sizeof(buffer), tmp);
	}
	telnet_send(buffer, (int)strlen(buffer));
}

void telnet_command(const char *format, ...)
{
	char buffer[1024];
	va_list ap;
	va_start(ap, format);
	vsprintf(buffer, format, ap);
	va_end(ap);
	
	telnet_send(buffer);
}

void telnet_printf(const char *format, ...)
{
	char buffer[1024];
	va_list ap;
	va_start(ap, format);
	vsprintf(buffer, format, ap);
	va_end(ap);
	
	if(fp_debugger != NULL) {
		fprintf(fp_debugger, "%s", buffer);
	}
	telnet_send(buffer);
}

bool telnet_gets(char *str, int n)
{
	char buffer[1024];
	int ptr = 0;
	
	telnet_command("\033[12l"); // local echo on
	telnet_command("\033[2l");  // key unlock
	
	while(!msdos_exit) {
		int len = recv(cli_socket, buffer, sizeof(buffer), 0);
		
		if(len > 0 && buffer[0] != 0xff) {
			for(int i = 0; i < len; i++) {
				if(buffer[i] == 0x0d || buffer[i] == 0x0a) {
					str[ptr] = 0;
					telnet_command("\033[2h");  // key lock
					telnet_command("\033[12h"); // local echo off
					return(!msdos_exit);
				} else if(buffer[i] == 0x08 || buffer[i] == 0x7f) {
					if(ptr > 0) {
						telnet_command("\033[0K"); // erase from cursor position
						ptr--;
					} else {
						telnet_command("\033[1C"); // move cursor forward
					}
				} else if(ptr < n - 1) {
					if(buffer[i] >= 0x20 && buffer[i] <= 0x7e) {
						str[ptr++] = buffer[i];
					}
				} else {
					telnet_command("\033[1D\033[0K"); // move cursor backward and erase from cursor position
				}
			}
		} else if(len == -1) {
			if(WSAGetLastError() != WSAEWOULDBLOCK) {
				return(false);
			}
		} else if(len == 0) {
			return(false);
		}
		Sleep(10);
	}
	return(!msdos_exit);
}

bool telnet_kbhit()
{
	char buffer[1024];
	
	if(!msdos_exit) {
		int len = recv(cli_socket, buffer, sizeof(buffer), 0);
		
		if(len > 0) {
			for(int i = 0; i < len; i++) {
				if(buffer[i] == 0x0d || buffer[i] == 0x0a) {
					return(true);
				}
			}
		} else if(len == 0) {
			return(true); // disconnected
		}
	}
	return(false);
}

bool telnet_disconnected()
{
	char buffer[1024];
	int len = recv(cli_socket, buffer, sizeof(buffer), 0);
	
	if(len == 0) {
		return(true);
	} else if(len == -1) {
		if(WSAGetLastError() != WSAEWOULDBLOCK) {
			return(true);
		}
	}
	return(false);
}

void telnet_set_color(int color)
{
	telnet_command("\033[%dm\033[3%dm", (color >> 3) & 1, (color & 7));
}

int debugger_dasm(char *buffer, size_t buffer_len, UINT32 pc, UINT32 eip, BOOL op32)
{
//	UINT8 *oprom = mem + (pc & ADDR_MASK);
	UINT8 oprom[16];
	
	for(int i = 0; i < 16; i++) {
		oprom[i] = read_byte((pc++) & ADDR_MASK);
	}
	
#if defined(HAS_I386) || defined(HAS_V30)
	if(op32) {
		return CPU_DISASSEMBLE(oprom, eip, true, buffer, buffer_len);
	} else
#endif
	return CPU_DISASSEMBLE(oprom, eip, false, buffer, buffer_len);
}

int debugger_dasm(char *buffer, size_t buffer_len, UINT32 pc, UINT32 eip)
{
#if defined(HAS_I386)
	return debugger_dasm(buffer, buffer_len, pc, eip, CPU_INST_OP32);
#elif defined(HAS_V30)
	return debugger_dasm(buffer, buffer_len, pc, eip, CPU_INST_8080);
#else
	return debugger_dasm(buffer, buffer_len, pc, eip, 0);
#endif
}

void debugger_regs_info(char *buffer, int r32)
{
	UINT32 flags = CPU_EFLAG;
	
#if defined(HAS_I386)
	if(r32) {
		sprintf(buffer, "EAX=%08X  EBX=%08X  ECX=%08X  EDX=%08X\nESP=%08X  EBP=%08X  ESI=%08X  EDI=%08X\nEIP=%08X  DS=%04X  ES=%04X  SS=%04X  CS=%04X  FS=%04x  GS=%04X  FLAG=[%s %c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]\n",
		CPU_EAX, CPU_EBX, CPU_ECX, CPU_EDX, CPU_ESP, CPU_EBP, CPU_ESI, CPU_EDI, CPU_EIP, CPU_DS, CPU_ES, CPU_SS, CPU_CS, CPU_FS, CPU_GS,
		CPU_STAT_PM ? "PE" : "--",
		(flags & 0x40000) ? 'A' : '-',
		(flags & 0x20000) ? 'V' : '-',
		(flags & 0x10000) ? 'R' : '-',
		(flags & 0x04000) ? 'N' : '-',
		(flags & 0x02000) ? '1' : '0',
		(flags & 0x01000) ? '1' : '0',
		(flags & 0x00800) ? 'O' : '-',
		(flags & 0x00400) ? 'D' : '-',
		(flags & 0x00200) ? 'I' : '-',
		(flags & 0x00100) ? 'T' : '-',
		(flags & 0x00080) ? 'S' : '-',
		(flags & 0x00040) ? 'Z' : '-',
		(flags & 0x00010) ? 'A' : '-',
		(flags & 0x00004) ? 'P' : '-',
		(flags & 0x00001) ? 'C' : '-');
	} else {
#endif
		sprintf(buffer, "AX=%04X  BX=%04X  CX=%04X  DX=%04X  SP=%04X  BP=%04X  SI=%04X  DI=%04X\nIP=%04X  DS=%04X  ES=%04X  SS=%04X  CS=%04X  FLAG=[%s %c%c%c%c%c%c%c%c%c%c%c%c%c%c%c]\n",
		CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SP, CPU_BP, CPU_SI, CPU_DI, CPU_EIP, CPU_DS, CPU_ES, CPU_SS, CPU_CS,
#if defined(HAS_I386)
		CPU_STAT_PM ? "PE" : "--",
#else
		"--",
#endif
		(flags & 0x40000) ? 'A' : '-',
		(flags & 0x20000) ? 'V' : '-',
		(flags & 0x10000) ? 'R' : '-',
		(flags & 0x04000) ? 'N' : '-',
		(flags & 0x02000) ? '1' : '0',
		(flags & 0x01000) ? '1' : '0',
		(flags & 0x00800) ? 'O' : '-',
		(flags & 0x00400) ? 'D' : '-',
		(flags & 0x00200) ? 'I' : '-',
		(flags & 0x00100) ? 'T' : '-',
		(flags & 0x00080) ? 'S' : '-',
		(flags & 0x00040) ? 'Z' : '-',
		(flags & 0x00010) ? 'A' : '-',
		(flags & 0x00004) ? 'P' : '-',
		(flags & 0x00001) ? 'C' : '-');
#if defined(HAS_I386)
	}
#endif
}

void debugger_regs_info(char *buffer)
{
#if defined(HAS_I386)
	debugger_regs_info(buffer, CPU_INST_OP32);
#else
	debugger_regs_info(buffer, 0);
#endif
}

void debugger_process_info(char *buffer)
{
	UINT16 psp_seg = current_psp;
	process_t *process;
	bool *check = (bool *)file_buffer;
	
	memset(file_buffer, 0, 0x10000);
	buffer[0] = '\0';
	
	while(!check[psp_seg] && (process  = msdos_process_info_get(psp_seg, false)) != NULL) {
		psp_t *psp = (psp_t *)(mem + (psp_seg << 4));
		char *file = process->module_path, *s;
		char tmp[8192];
		
		while((s = my_strstr(file, "\\")) != NULL) {
			file = s + 1;
		}
		my_snprintf(tmp, sizeof(tmp), "PSP=%04X  ENV=%04X  RETURN=%04X:%04X  PROGRAM=%s\n", psp_seg, psp->env_seg, psp->int_22h.w.h, psp->int_22h.w.l, my_strupr(file));
		my_strcat_s(tmp, sizeof(tmp), buffer);
		strcpy(buffer, tmp);
		
		check[psp_seg] = true;
		psp_seg = psp->parent_psp;
	}
}

UINT32 debugger_get_val(const char *str)
{
	char tmp[1024];
	
	if(str == NULL || strlen(str) == 0) {
		return(0);
	}
	my_strcpy_s(tmp, sizeof(tmp), str);
	
	if(strlen(tmp) == 3 && tmp[0] == '\'' && tmp[2] == '\'') {
		// ank
		return(tmp[1] & 0xff);
	} else if(tmp[0] == '%') {
		// decimal
		return(strtoul(tmp + 1, NULL, 10));
	}
	return(strtoul(tmp, NULL, 16));
}

UINT32 debugger_get_seg(const char *str, UINT32 val)
{
	char tmp[1024], *s;
	
	if(str == NULL || strlen(str) == 0) {
		return(val);
	}
	my_strcpy_s(tmp, sizeof(tmp), str);
	
	if((s = my_strstr(tmp, ":")) != NULL) {
		// 0000:0000
		*s = '\0';
		return(debugger_get_val(tmp));
	}
	return(val);
}

UINT32 debugger_get_ofs(const char *str)
{
	char tmp[1024], *s;
	
	if(str == NULL || strlen(str) == 0) {
		return(0);
	}
	my_strcpy_s(tmp, sizeof(tmp), str);
	
	if((s = my_strstr(tmp, ":")) != NULL) {
		// 0000:0000
		return(debugger_get_val(s + 1));
	}
	return(debugger_get_val(tmp));
}

UINT8 debugger_hexatob(char *value)
{
	char tmp[3];
	tmp[0] = value[0];
	tmp[1] = value[1];
	tmp[2] = '\0';
	return (UINT8)strtoul(tmp, NULL, 16);
}

UINT16 debugger_hexatow(char *value)
{
	char tmp[5];
	tmp[0] = value[0];
	tmp[1] = value[1];
	tmp[2] = value[2];
	tmp[3] = value[3];
	tmp[4] = '\0';
	return (UINT16)strtoul(tmp, NULL, 16);
}

void debugger_main()
{
	char buffer[8192];

	// this	breaks echo with windows telnet
	//buffer[0] = 0xff; // IAC
	//buffer[1] = 0xfb; // WILL
	//buffer[2] = 0x01; // ECHO
	//telnet_send(buffer, 3);
	
	telnet_command("\033[20h"); // cr-lf
	
	force_suspend = true;
	now_going = false;
	now_debugging = true;
	Sleep(100);
	
	if(!msdos_exit && !now_suspended) {
		telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
		telnet_printf("waiting until cpu is suspended...\n");
	}
	while(!msdos_exit && !now_suspended) {
		if(telnet_disconnected()) {
			break;
		}
		Sleep(10);
	}
	
	telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
	debugger_process_info(buffer);
	telnet_printf("%s", buffer);
	debugger_regs_info(buffer);
	telnet_printf("%s", buffer);
	telnet_set_color(TELNET_RED | TELNET_INTENSITY);
	telnet_printf("breaked at %08X(%04X:%04X)\n", CPU_GET_PREV_PC(), CPU_PREV_CS, CPU_PREV_EIP);
	telnet_set_color(TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
	debugger_dasm(buffer, sizeof(buffer), CPU_GET_NEXT_PC(), CPU_EIP);
	telnet_printf("next\t%08X(%04X:%04X)  %s\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP, buffer);
	telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
	
	#define MAX_COMMAND_LEN	64
	
	char command[MAX_COMMAND_LEN + 1];
	char prev_command[MAX_COMMAND_LEN + 1] = {0};
	char file_path[MAX_PATH] = "debug.bin";
	
	UINT32 data_seg = CPU_DS;
	UINT32 data_ofs = 0;
	UINT32 dasm_seg = CPU_CS;
	UINT32 dasm_ofs = CPU_EIP;
	UINT32 dasm_adr = CPU_GET_NEXT_PC();
	
	while(!msdos_exit) {
#ifdef EXPORT_DEBUG_TO_FILE
		if(fp_debug_log != NULL) {
			fflush(fp_debug_log);
		}
#endif
		telnet_printf("- ");
		command[0] = '\0';
		
		if(fi_debugger != NULL) {
			while(command[0] == '\0') {
				if(fgets(command, sizeof(command), fi_debugger) == NULL) {
					break;
				}
				while(strlen(command) > 0 && (command[strlen(command) - 1] == 0x0d || command[strlen(command) - 1] == 0x0a)) {
					command[strlen(command) - 1] = '\0';
				}
			}
			if(command[0] != '\0') {
				telnet_command("%s\n", command);
			}
		}
		if(command[0] == '\0') {
			if(!telnet_gets(command, sizeof(command))) {
				break;
			}
		}
		if(command[0] == '\0') {
			my_strcpy_s(command, sizeof(command), prev_command);
		} else {
			my_strcpy_s(prev_command, sizeof(prev_command), command);
		}
		if(fp_debugger != NULL) {
			fprintf(fp_debugger, "%s\n", command);
		}
		
		if(!msdos_exit && command[0] != 0) {
			char *params[32], *token = NULL, *context = NULL;
			int num = 0;
			FILE *fp = NULL;
			
			if((token = my_strtok(command, " ")) != NULL) {
				params[num++] = token;
				while(num < 32 && (token = my_strtok(NULL, " ")) != NULL) {
					params[num++] = token;
				}
			}
			if(num == 0) {
				// do nothing
			} else if(_stricmp(params[0], "D") == 0) {
				if(num <= 3) {
					bool pmode = CPU_STAT_PM && !CPU_STAT_VM86;
					if(num >= 2) {
						data_seg = debugger_get_seg(params[1], data_seg);
						data_ofs = debugger_get_ofs(params[1]);
					}
					UINT32 end_seg = data_seg;
					UINT32 end_ofs = data_ofs + 8 * 16 - 1;
					if(!pmode && num == 3) {
						end_seg = debugger_get_seg(params[2], data_seg);
						end_ofs = debugger_get_ofs(params[2]);
					}
					UINT64 start_addr = CPU_TRANS_CODE_ADDR(data_seg, data_ofs);
					UINT64 end_addr = CPU_TRANS_CODE_ADDR(end_seg, end_ofs);
//					bool is_sjis = false;
					
					for(UINT64 addr = (start_addr & ~0x0f); addr <= (end_addr | 0x0f); addr++) {
						if((addr & 0x0f) == 0) {
							if(!pmode) {
								if((data_ofs = addr - (data_seg << 4)) > 0xffff) {
									data_seg += 0x1000;
									data_ofs -= 0x10000;
								}
							} else if(addr > start_addr) {
								data_ofs += 16;
							}
							telnet_printf("%06X:%04X ", data_seg, data_ofs);
							memset(buffer, 0, sizeof(buffer));
						}
						if(addr < start_addr || addr > end_addr) {
							telnet_printf("   ");
							buffer[addr & 0x0f] = ' ';
						} else {
							UINT8 data = read_byte(addr & ADDR_MASK);
							telnet_printf(" %02X", data);
//							if(is_sjis) {
//								buffer[addr & 0x0f] = data;
//								is_sjis = false;
//							} else if(((data >= 0x81 && data <= 0x9f) || (data >= 0xe0 && data <= 0xef)) && (addr & 0x0f) < 0x0f) {
//								buffer[addr & 0x0f] = data;
//								is_sjis = true;
//							} else
							if((data >= 0x20 && data <= 0x7e)/* || (data >= 0xa1 && data <= 0xdf)*/) {
								buffer[addr & 0x0f] = data;
							} else {
								buffer[addr & 0x0f] = '.';
							}
						}
						if((addr & 0x0f) == 0x0f) {
							telnet_printf("  %s\n", buffer);
						}
					}
					if(!pmode && (data_ofs = (end_addr + 1) - (data_seg << 4)) > 0xffff) {
						data_seg += 0x1000;
						data_ofs -= 0x10000;
					}
					prev_command[1] = '\0'; // remove parameters to dump continuously
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "E") == 0 || _stricmp(params[0], "EB") == 0) {
				if(num >= 3) {
					UINT32 seg = debugger_get_seg(params[1], data_seg);
					UINT32 ofs = debugger_get_ofs(params[1]);
					for(int i = 2, j = 0; i < num; i++, j++) {
						write_byte(((seg << 4) + (ofs + j)) & ADDR_MASK, debugger_get_val(params[i]) & 0xff);
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "EW") == 0) {
				if(num >= 3) {
					UINT32 seg = debugger_get_seg(params[1], data_seg);
					UINT32 ofs = debugger_get_ofs(params[1]);
					for(int i = 2, j = 0; i < num; i++, j += 2) {
						write_word(((seg << 4) + (ofs + j)) & ADDR_MASK, debugger_get_val(params[i]) & 0xffff);
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "ED") == 0) {
				if(num >= 3) {
					UINT32 seg = debugger_get_seg(params[1], data_seg);
					UINT32 ofs = debugger_get_ofs(params[1]);
					for(int i = 2, j = 0; i < num; i++, j += 4) {
						write_dword(((seg << 4) + (ofs + j)) & ADDR_MASK, debugger_get_val(params[i]));
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "EA") == 0) {
				if(num >= 3) {
					UINT32 seg = debugger_get_seg(params[1], data_seg);
					UINT32 ofs = debugger_get_ofs(params[1]);
					my_strcpy_s(buffer, sizeof(buffer), prev_command);
					if((token = my_strtok(buffer, "\"")) != NULL && (token = my_strtok(NULL, "\"")) != NULL) {
						int len = (int)strlen(token);
						for(int i = 0; i < len; i++) {
							write_byte(((seg << 4) + (ofs + i)) & ADDR_MASK, token[i] & 0xff);
						}
					} else {
						telnet_printf("invalid parameter\n");
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "I") == 0 || _stricmp(params[0], "IB") == 0) {
				if(num == 2) {
					telnet_printf("%02X\n", read_io_byte(debugger_get_val(params[1])) & 0xff);
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "IW") == 0) {
				if(num == 2) {
					telnet_printf("%04X\n", read_io_word(debugger_get_val(params[1])) & 0xffff);
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "ID") == 0) {
				if(num == 2) {
					telnet_printf("%08X\n", read_io_dword(debugger_get_val(params[1])));
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "O") == 0 || _stricmp(params[0], "OB") == 0) {
				if(num == 3) {
					write_io_byte(debugger_get_val(params[1]), debugger_get_val(params[2]) & 0xff);
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "OW") == 0) {
				if(num == 3) {
					write_io_word(debugger_get_val(params[1]), debugger_get_val(params[2]) & 0xffff);
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "OD") == 0) {
				if(num == 3) {
					write_io_dword(debugger_get_val(params[1]), debugger_get_val(params[2]));
				} else {
					telnet_printf("invalid parameter number\n");
				}
#if defined(HAS_I386)
			} else if(_stricmp(params[0], "RX") == 0) {
				debugger_regs_info(buffer, 1);
				telnet_printf("%s", buffer);
#endif
			} else if(_stricmp(params[0], "R") == 0) {
				if(num == 1) {
					debugger_regs_info(buffer);
					telnet_printf("%s", buffer);
				} else if(num == 3) {
#if defined(HAS_I386)
					if(_stricmp(params[1], "EAX") == 0) {
						CPU_EAX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "EBX") == 0) {
						CPU_EBX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "ECX") == 0) {
						CPU_ECX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "EDX") == 0) {
						CPU_EDX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "ESP") == 0) {
						CPU_ESP = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "EBP") == 0) {
						CPU_EBP = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "ESI") == 0) {
						CPU_ESI = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "EDI") == 0) {
						CPU_EDI = debugger_get_val(params[2]);
					} else
#endif
					if(_stricmp(params[1], "AX") == 0) {
						CPU_AX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "BX") == 0) {
						CPU_BX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "CX") == 0) {
						CPU_CX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "DX") == 0) {
						CPU_DX = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "SP") == 0) {
						CPU_SP = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "BP") == 0) {
						CPU_BP = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "SI") == 0) {
						CPU_SI = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "DI") == 0) {
						CPU_DI = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "IP") == 0 || _stricmp(params[1], "EIP") == 0) {
#if defined(HAS_I386)
						if(CPU_INST_OP32) {
							CPU_SET_EIP(debugger_get_val(params[2]));
						} else {
							CPU_SET_EIP(debugger_get_val(params[2]) & 0xffff);
						}
#else
						CPU_SET_PC((CPU_CS_BASE + (debugger_get_val(params[2]) & 0xffff)) & ADDR_MASK);
#endif
					} else if(_stricmp(params[1], "AL") == 0) {
						CPU_AL = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "AH") == 0) {
						CPU_AH = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "BL") == 0) {
						CPU_BL = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "BH") == 0) {
						CPU_BH = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "CL") == 0) {
						CPU_CL = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "CH") == 0) {
						CPU_CH = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "DL") == 0) {
						CPU_DL = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "DH") == 0) {
						CPU_DH = debugger_get_val(params[2]);
					} else if(_stricmp(params[1], "CF") == 0) {
						CPU_SET_C_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "PF") == 0) {
						CPU_SET_P_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "AF") == 0) {
						CPU_SET_A_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "ZF") == 0) {
						CPU_SET_Z_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "SF") == 0) {
						CPU_SET_S_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "TF") == 0) {
						CPU_SET_T_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "IF") == 0) {
						CPU_SET_I_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "DF") == 0) {
						CPU_SET_D_FLAG(debugger_get_val(params[2]) != 0);
					} else if(_stricmp(params[1], "OF") == 0) {
						CPU_SET_O_FLAG(debugger_get_val(params[2]) != 0);
					} else {
						telnet_printf("unknown register %s\n", params[1]);
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
#if defined(HAS_I386)
			} else if(_stricmp(params[0], "SELBASE") == 0) {
				if(num == 2) {
					if(CPU_STAT_PM && !CPU_STAT_VM86) {
						telnet_printf("%08x\n", CPU_TRANS_CODE_ADDR(debugger_get_val(params[1]), 0));
					} else {
						telnet_printf("invalid selector\n");
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "GDTBASE") == 0) {
				telnet_printf("%08x\n", CPU_GDTR_BASE, 0);
			} else if(_stricmp(params[0], "IDTBASE") == 0) {
				telnet_printf("%08x\n", CPU_IDTR_BASE, 0);
			} else if(_stricmp(params[0], "TRANS") == 0) {
				if(num == 2) {
					telnet_printf("%08x\n", CPU_TRANS_PAGING_ADDR(debugger_get_val(params[1])));
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "CR") == 0) {
				if(num == 2) {
					uint32_t val;
					switch (debugger_get_val(params[1])) {
					case 0:
						val = CPU_CR0;
						break;
					case 2:
						val = CPU_CR2;
						break;
					case 3:
						val = CPU_CR3;
						break;
					case 4:
						val = CPU_CR4;
						break;
					default:
						val = -1;
						telnet_printf("invalid CR reg\n");
						break;
					}
					if(val != -1) {
						telnet_printf("%08x\n", val);
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
#endif
			} else if(_stricmp(params[0], "S") == 0) {
				if(num >= 4) {
					UINT32 cur_seg = debugger_get_seg(params[1], data_seg);
					UINT32 cur_ofs = debugger_get_ofs(params[1]);
					UINT32 end_seg = debugger_get_seg(params[2], cur_seg);
					UINT32 end_ofs = debugger_get_ofs(params[2]);
					UINT8 list[32];
					
					for(int i = 3, j = 0; i < num && j < 32; i++, j++) {
						list[j] = debugger_get_val(params[i]);
					}
					while((cur_seg << 4) + cur_ofs <= (end_seg << 4) + end_ofs) {
						bool found = true;
						for(int i = 3, j = 0; i < num && j < 32; i++, j++) {
							if(read_byte(((cur_seg << 4) + (cur_ofs + j)) & ADDR_MASK) != list[j]) {
								found = false;
								break;
							}
						}
						if(found) {
							telnet_printf("%04X:%04X\n", cur_seg, cur_ofs);
						}
						if((cur_ofs += 1) > 0xffff) {
							cur_seg += 0x1000;
							cur_ofs -= 0x10000;
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "U") == 0) {
				if(num <= 3) {
					if(num >= 2) {
						dasm_seg = debugger_get_seg(params[1], dasm_seg);
						dasm_ofs = debugger_get_ofs(params[1]);
						dasm_adr = CPU_TRANS_CODE_ADDR(dasm_seg, dasm_ofs);
					}
					if(num == 3) {
						UINT32 end_seg = debugger_get_seg(params[2], dasm_seg);
						UINT32 end_ofs = debugger_get_ofs(params[2]);
						UINT32 end_adr = CPU_TRANS_CODE_ADDR(end_seg, end_ofs);
						
						while(dasm_adr <= end_adr) {
							int len = debugger_dasm(buffer, sizeof(buffer), dasm_adr, dasm_ofs);
							telnet_printf("%08X(%04X:%04X)  ", dasm_adr, dasm_seg, dasm_ofs);
							for(int i = 0; i < len; i++) {
								telnet_printf("%02X", read_byte((dasm_adr + i) & ADDR_MASK));
							}
							for(int i = len; i < 8; i++) {
								telnet_printf("  ");
							}
							telnet_printf("  %s\n", buffer);
							dasm_ofs += len;
							dasm_adr += len;
						}
					} else {
						for(int i = 0; i < 16; i++) {
							int len = debugger_dasm(buffer, sizeof(buffer), dasm_adr, dasm_ofs);
							telnet_printf("%08X(%04X:%04X)  ", dasm_adr, dasm_seg, dasm_ofs);
							for(int j = 0; j < len; j++) {
								telnet_printf("%02X", read_byte((dasm_adr + j) & ADDR_MASK));
							}
							for(int j = len; j < 8; j++) {
								telnet_printf("  ");
							}
							telnet_printf("  %s\n", buffer);
							dasm_ofs += len;
							dasm_adr += len;
						}
					}
					prev_command[1] = '\0'; // remove parameters to disassemble continuously
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "UT") == 0) {
				if(num <= 3) {
					int steps = 128;
					if(num >= 2) {
						steps = min((int)debugger_get_val(params[1]), MAX_CPU_TRACE);
					}
					for(int i = MAX_CPU_TRACE - steps; i < MAX_CPU_TRACE; i++) {
						int index = (cpu_trace_ptr + i) & (MAX_CPU_TRACE - 1);
						if(cpu_trace[index].pc != 0) {
							int len = debugger_dasm(buffer, sizeof(buffer), cpu_trace[index].pc, cpu_trace[index].eip);
							telnet_printf("%08X(%04X:%04X)  ", cpu_trace[index].pc, cpu_trace[index].cs, cpu_trace[index].eip);
							for(int j = 0; j < len; j++) {
								telnet_printf("%02X", read_byte((cpu_trace[index].pc + j) & ADDR_MASK));
							}
							for(int j = len; j < 8; j++) {
								telnet_printf("  ");
							}
							telnet_printf("  %s\n", buffer);
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "H") == 0) {
				if(num == 3) {
					UINT32 l = debugger_get_val(params[1]);
					UINT32 r = debugger_get_val(params[2]);
					telnet_printf("%08X  %08X\n", l + r, l - r);
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "N") == 0) {
				if(num >= 2 && params[1][0] == '\"') {
					my_strcpy_s(buffer, sizeof(buffer), prev_command);
					if((token = my_strtok_s(buffer, "\"", &context)) != NULL && (token = my_strtok_s(NULL, "\"", &context)) != NULL) {
						my_strcpy_s(file_path, sizeof(file_path), token);
					} else {
						telnet_printf("invalid parameter\n");
					}
				} else if(num == 2) {
					my_strcpy_s(file_path, sizeof(file_path), params[1]);
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "L") == 0) {
				if(check_file_extension(file_path, ".hex")) {
					if((fp = fopen(file_path, "r")) != NULL) {
						UINT32 start_seg = data_seg;
						UINT32 start_ofs = 0; // temporary
						if(num >= 2) {
							start_seg = debugger_get_seg(params[1], start_seg);
							start_ofs = debugger_get_ofs(params[1]);
						}
						UINT32 start_addr = (start_seg << 4) + start_ofs;
						UINT32 linear = 0, segment = 0;
						char line[1024];
						while(fgets(line, sizeof(line), fp) != NULL) {
							if(line[0] != ':') continue;
							int type = debugger_hexatob(line + 7);
							if(type == 0x00) {
								UINT32 bytes = debugger_hexatob(line + 1);
								UINT32 addr = debugger_hexatow(line + 3) + start_addr + linear + segment;
								for(UINT32 i = 0; i < bytes; i++) {
									write_byte((addr + i) & ADDR_MASK, debugger_hexatob(line + 9 + 2 * i));
								}
							} else if(type == 0x01) {
								break;
							} else if(type == 0x02) {
								segment = debugger_hexatow(line + 9) << 4;
								start_addr = 0;
							} else if(type == 0x04) {
								linear = debugger_hexatow(line + 9) << 16;
								start_addr = 0;
							}
						}
						fclose(fp);
					} else {
						telnet_printf("can't open %s\n", file_path);
					}
				} else {
					if((fp = fopen(file_path, "rb")) != NULL) {
						UINT32 start_seg = data_seg;
						UINT32 start_ofs = 0x100; // temporary
						if(num >= 2) {
							start_seg = debugger_get_seg(params[1], start_seg);
							start_ofs = debugger_get_ofs(params[1]);
						}
						UINT32 end_seg = start_seg;
						UINT32 end_ofs = 0xffff;
						if(num == 3) {
							end_seg = debugger_get_seg(params[2], end_seg);
							end_ofs = debugger_get_ofs(params[2]);
						}
						UINT32 start_addr = (start_seg << 4) + start_ofs;
						UINT32 end_addr = (end_seg << 4) + end_ofs;
						for(UINT32 addr = start_addr; addr <= end_addr; addr++) {
							int data = fgetc(fp);
							if(data == EOF) {
								break;
							}
							write_byte(addr & ADDR_MASK, data);
						}
						fclose(fp);
					} else {
						telnet_printf("can't open %s\n", file_path);
					}
				}
			} else if(_stricmp(params[0], "W") == 0) {
				if(num == 3) {
					UINT32 start_seg = debugger_get_seg(params[1], data_seg);
					UINT32 start_ofs = debugger_get_ofs(params[1]);
					UINT32 end_seg = debugger_get_seg(params[2], start_seg);
					UINT32 end_ofs = debugger_get_ofs(params[2]);
					UINT32 start_addr = (start_seg << 4) + start_ofs;
					UINT32 end_addr = (end_seg << 4) + end_ofs;
					if(check_file_extension(file_path, ".hex")) {
						if((fp = fopen(file_path, "w")) != NULL) {
							UINT32 addr = start_addr;
							while(addr <= end_addr) {
								UINT32 len = min(end_addr - addr + 1, (UINT32)16);
								UINT32 sum = len + ((addr >> 8) & 0xff) + (addr & 0xff) + 0x00;
								fprintf(fp, ":%02X%04X%02X", len, addr & 0xffff, 0x00);
								for(UINT32 i = 0; i < len; i++) {
									UINT8 data = read_byte((addr++) & ADDR_MASK);
									sum += data;
									fprintf(fp, "%02X", data);
								}
								fprintf(fp, "%02X\n", (0x100 - (sum & 0xff)) & 0xff);
							}
							fprintf(fp, ":00000001FF\n");
							fclose(fp);
						} else {
							telnet_printf("can't open %s\n", file_path);
						}
					} else {
						if((fp = fopen(file_path, "wb")) != NULL) {
							for(UINT32 addr = start_addr; addr <= end_addr; addr++) {
								fputc(read_byte(addr & ADDR_MASK), fp);
							}
							fclose(fp);
						} else {
							telnet_printf("can't open %s\n", file_path);
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "BP") == 0 || _stricmp(params[0], "RBP") == 0 || _stricmp(params[0], "WBP") == 0) {
				break_point_t *break_point_ptr;
				#define GET_BREAK_POINT_PTR() { \
					if(params[0][0] == 'R' || params[0][0] == 'r') { \
						break_point_ptr = &rd_break_point; \
					} else if(params[0][0] == 'W' || params[0][0] == 'w') { \
						break_point_ptr = &wr_break_point; \
					} else if(params[0][0] == 'I' || params[0][0] == 'i') { \
						break_point_ptr = &in_break_point; \
					} else if(params[0][0] == 'O' || params[0][0] == 'o') { \
						break_point_ptr = &out_break_point; \
					} else { \
						break_point_ptr = &break_point; \
					} \
				}
				GET_BREAK_POINT_PTR();
				if(num == 2) {
					UINT32 seg = 0;
					if(params[0][0] == 'R' || params[0][0] == 'r' || params[0][0] == 'W' || params[0][0] == 'w') {
						seg = debugger_get_seg(params[1], data_seg);
					} else {
						seg = debugger_get_seg(params[1], CPU_CS);
					}
					UINT32 ofs = debugger_get_ofs(params[1]);
					bool found = false;
					for(int i = 0; i < MAX_BREAK_POINTS && !found; i++) {
						if(break_point_ptr->table[i].status == 0 || (break_point_ptr->table[i].seg == seg && break_point_ptr->table[i].ofs == ofs)) {
							break_point_ptr->table[i].addr = (seg << 4) + ofs;
							break_point_ptr->table[i].seg = seg;
							break_point_ptr->table[i].ofs = ofs;
							break_point_ptr->table[i].status = 1;
							found = true;
						}
					}
					if(!found) {
						telnet_printf("too many break points\n");
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "IBP") == 0 || _stricmp(params[0], "OBP") == 0) {
				break_point_t *break_point_ptr;
				GET_BREAK_POINT_PTR();
				if(num == 2) {
					UINT32 addr = debugger_get_val(params[1]);
					bool found = false;
					for(int i = 0; i < MAX_BREAK_POINTS && !found; i++) {
						if(break_point_ptr->table[i].status == 0 || break_point_ptr->table[i].addr == addr) {
							break_point_ptr->table[i].addr = addr;
							break_point_ptr->table[i].status = 1;
							found = true;
						}
					}
					if(!found) {
						telnet_printf("too many break points\n");
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "BC") == 0 || _stricmp(params[0], "RBC") == 0 || _stricmp(params[0], "WBC") == 0 || _stricmp(params[0], "IBC") == 0 || _stricmp(params[0], "OBC") == 0) {
				break_point_t *break_point_ptr;
				GET_BREAK_POINT_PTR();
				if(num == 2 && (_stricmp(params[1], "*") == 0 || _stricmp(params[1], "ALL") == 0)) {
					memset(break_point_ptr, 0, sizeof(break_point_t));
				} else if(num >= 2) {
					for(int i = 1; i < num; i++) {
						int index = debugger_get_val(params[i]);
						if(!(index >= 1 && index <= MAX_BREAK_POINTS)) {
							telnet_printf("invalid index %x\n", index);
						} else {
							break_point_ptr->table[index - 1].addr = 0;
							break_point_ptr->table[index - 1].seg = 0;
							break_point_ptr->table[index - 1].ofs = 0;
							break_point_ptr->table[index - 1].status = 0;
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "BD") == 0 || _stricmp(params[0], "RBD") == 0 || _stricmp(params[0], "WBD") == 0 || _stricmp(params[0], "IBD") == 0 || _stricmp(params[0], "OBD") == 0 ||
			          _stricmp(params[0], "BE") == 0 || _stricmp(params[0], "RBE") == 0 || _stricmp(params[0], "WBE") == 0 || _stricmp(params[0], "IBE") == 0 || _stricmp(params[0], "OBE") == 0) {
				break_point_t *break_point_ptr;
				GET_BREAK_POINT_PTR();
				bool enabled = (params[0][strlen(params[0]) - 1] == 'E' || params[0][strlen(params[0]) - 1] == 'e');
				if(num == 2 && (_stricmp(params[1], "*") == 0 || _stricmp(params[1], "ALL") == 0)) {
					for(int i = 0; i < MAX_BREAK_POINTS; i++) {
						if(break_point_ptr->table[i].status != 0) {
							break_point_ptr->table[i].status = enabled ? 1 : -1;
						}
					}
				} else if(num >= 2) {
					for(int i = 1; i < num; i++) {
						int index = debugger_get_val(params[i]);
						if(!(index >= 1 && index <= MAX_BREAK_POINTS)) {
							telnet_printf("invalid index %x\n", index);
						} else if(break_point_ptr->table[index - 1].status == 0) {
							telnet_printf("break point %x is null\n", index);
						} else {
							break_point_ptr->table[index - 1].status = enabled ? 1 : -1;
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "BL") == 0 || _stricmp(params[0], "RBL") == 0 || _stricmp(params[0], "WBL") == 0) {
				break_point_t *break_point_ptr;
				GET_BREAK_POINT_PTR();
				if(num == 1) {
					for(int i = 0; i < MAX_BREAK_POINTS; i++) {
						if(break_point_ptr->table[i].status) {
							telnet_printf("%d %c %08X(%04X:%04X)\n", i + 1,
								break_point_ptr->table[i].status == 1 ? 'e' : 'd',
								break_point_ptr->table[i].addr,
								break_point_ptr->table[i].seg,
								break_point_ptr->table[i].ofs
							);
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "IBL") == 0 || _stricmp(params[0], "OBL") == 0) {
				break_point_t *break_point_ptr;
				GET_BREAK_POINT_PTR();
				if(num == 1) {
					for(int i = 0; i < MAX_BREAK_POINTS; i++) {
						if(break_point_ptr->table[i].status) {
							telnet_printf("%d %c %04X\n", i + 1, break_point_ptr->table[i].status == 1 ? 'e' : 'd', break_point_ptr->table[i].addr);
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "INTBP") == 0) {
				if(num >= 2 && num <= 4) {
					int int_num = debugger_get_val(params[1]);
					UINT8 ah = 0, ah_registered = 0;
					UINT8 al = 0, al_registered = 0;
					if(num >= 3) {
						ah = debugger_get_val(params[2]);
						ah_registered = 1;
					}
					if(num == 4) {
						al = debugger_get_val(params[3]);
						al_registered = 1;
					}
					bool found = false;
					for(int i = 0; i < MAX_BREAK_POINTS && !found; i++) {
						if(int_break_point.table[i].status == 0 || (
						   int_break_point.table[i].int_num == int_num &&
						   int_break_point.table[i].ah == ah && int_break_point.table[i].ah_registered == ah_registered &&
						   int_break_point.table[i].al == al && int_break_point.table[i].al_registered == al_registered)) {
							int_break_point.table[i].int_num = int_num;
							int_break_point.table[i].ah = ah;
							int_break_point.table[i].ah_registered = ah_registered;
							int_break_point.table[i].al = al;
							int_break_point.table[i].al_registered = al_registered;
							int_break_point.table[i].status = 1;
							found = true;
						}
					}
					if(!found) {
						telnet_printf("too many break points\n");
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "INTBC") == 0) {
				if(num == 2 && (_stricmp(params[1], "*") == 0 || _stricmp(params[1], "ALL") == 0)) {
					memset(&int_break_point, 0, sizeof(int_break_point_t));
				} else if(num >= 2) {
					for(int i = 1; i < num; i++) {
						int index = debugger_get_val(params[i]);
						if(!(index >= 1 && index <= MAX_BREAK_POINTS)) {
							telnet_printf("invalid index %x\n", index);
						} else {
							int_break_point.table[index - 1].int_num = 0;
							int_break_point.table[index - 1].ah = 0;
							int_break_point.table[index - 1].ah_registered = 0;
							int_break_point.table[index - 1].al = 0;
							int_break_point.table[index - 1].al_registered = 0;
							int_break_point.table[index - 1].status = 0;
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "INTBD") == 0 || _stricmp(params[0], "INTBE") == 0) {
				bool enabled = (params[0][strlen(params[0]) - 1] == 'E' || params[0][strlen(params[0]) - 1] == 'e');
				if(num == 2 && (_stricmp(params[1], "*") == 0 || _stricmp(params[1], "ALL") == 0)) {
					for(int i = 0; i < MAX_BREAK_POINTS; i++) {
						if(int_break_point.table[i].status != 0) {
							int_break_point.table[i].status = enabled ? 1 : -1;
						}
					}
				} else if(num >= 2) {
					for(int i = 1; i < num; i++) {
						int index = debugger_get_val(params[i]);
						if(!(index >= 1 && index <= MAX_BREAK_POINTS)) {
							telnet_printf("invalid index %x\n", index);
						} else if(int_break_point.table[index - 1].status == 0) {
							telnet_printf("break point %x is null\n", index);
						} else {
							int_break_point.table[index - 1].status = enabled ? 1 : -1;
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "INTBL") == 0) {
				if(num == 1) {
					for(int i = 0; i < MAX_BREAK_POINTS; i++) {
						if(int_break_point.table[i].status) {
							telnet_printf("%d %c %02X", i + 1, int_break_point.table[i].status == 1 ? 'e' : 'd', int_break_point.table[i].int_num);
							if(int_break_point.table[i].ah_registered) {
								telnet_printf(" %02X", int_break_point.table[i].ah);
							}
							if(int_break_point.table[i].al_registered) {
								telnet_printf(" %02X", int_break_point.table[i].al);
							}
							telnet_printf("\n");
						}
					}
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "G") == 0 || _stricmp(params[0], "P") == 0) {
				if(num == 1 || num == 2) {
					break_point_t break_point_stored;
					bool break_points_stored = false;
					
					if(_stricmp(params[0], "P") == 0) {
						memcpy(&break_point_stored, &break_point, sizeof(break_point_t));
						memset(&break_point, 0, sizeof(break_point_t));
						break_points_stored = true;
						
						break_point.table[0].seg = CPU_CS;
						break_point.table[0].ofs = CPU_EIP + debugger_dasm(buffer, sizeof(buffer), CPU_GET_NEXT_PC(), CPU_EIP);
						break_point.table[0].status = 1;
					} else if(num >= 2) {
						memcpy(&break_point_stored, &break_point, sizeof(break_point_t));
						memset(&break_point, 0, sizeof(break_point_t));
						break_points_stored = true;
						
						UINT32 seg = debugger_get_seg(params[1], CPU_CS);
						UINT32 ofs = debugger_get_ofs(params[1]);
						break_point.table[0].seg = seg;
						break_point.table[0].ofs = ofs;
						break_point.table[0].status = 1;
					}
					break_point.hit = rd_break_point.hit = wr_break_point.hit = in_break_point.hit = out_break_point.hit = int_break_point.hit = 0;
					now_going = true;
					now_suspended = false;
					
					telnet_command("\033[2l"); // key unlock
					while(!msdos_exit && !now_suspended) {
						if(telnet_kbhit()) {
							break;
						}
						Sleep(10);
					}
					now_going = false;
					telnet_command("\033[2h"); // key lock
					
					if(!(break_point.hit || rd_break_point.hit || wr_break_point.hit || in_break_point.hit || out_break_point.hit || int_break_point.hit)) {
						Sleep(100);
						if(!msdos_exit && !now_suspended) {
							telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
							telnet_printf("waiting until cpu is suspended...\n");
						}
					}
					while(!msdos_exit && !now_suspended) {
						if(telnet_disconnected()) {
							break;
						}
						Sleep(10);
					}
					dasm_seg = CPU_CS;
					dasm_ofs = CPU_EIP;
					dasm_adr = CPU_GET_NEXT_PC();
					
					telnet_set_color(TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
					debugger_dasm(buffer, sizeof(buffer), CPU_GET_PREV_PC(), CPU_PREV_EIP);
					telnet_printf("done\t%08X(%04X:%04X)  %s\n", CPU_GET_PREV_PC(), CPU_PREV_CS, CPU_PREV_EIP, buffer);
					
					telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
					debugger_regs_info(buffer);
					telnet_printf("%s", buffer);
					
					if(break_point.hit) {
						if(_stricmp(params[0], "G") == 0 && num == 1) {
							telnet_set_color(TELNET_RED | TELNET_INTENSITY);
							telnet_printf("breaked at %08X(%04X:%04X): break point is hit\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP);
						}
					} else if(rd_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): memory %04X:%04X was read at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						rd_break_point.table[rd_break_point.hit - 1].seg, rd_break_point.table[rd_break_point.hit - 1].ofs,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(wr_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): memory %04X:%04X was written at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						wr_break_point.table[wr_break_point.hit - 1].seg, wr_break_point.table[wr_break_point.hit - 1].ofs,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(in_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): port %04X was read at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						in_break_point.table[in_break_point.hit - 1].addr,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(out_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): port %04X was written at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						out_break_point.table[out_break_point.hit - 1].addr,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(int_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): INT %02X", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP, int_break_point.table[int_break_point.hit - 1].int_num);
						if(int_break_point.table[int_break_point.hit - 1].ah_registered) {
							telnet_printf(" AH=%02X", int_break_point.table[int_break_point.hit - 1].ah);
						}
						if(int_break_point.table[int_break_point.hit - 1].al_registered) {
							telnet_printf(" AL=%02X", int_break_point.table[int_break_point.hit - 1].al);
						}
						telnet_printf(" is raised at %08X(%04X:%04X)\n", CPU_GET_PREV_PC(), CPU_PREV_CS, CPU_PREV_EIP);
					} else {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): enter key was pressed\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP);
					}
					if(break_points_stored) {
						memcpy(&break_point, &break_point_stored, sizeof(break_point_t));
					}
					telnet_set_color(TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
					debugger_dasm(buffer, sizeof(buffer), CPU_GET_NEXT_PC(), CPU_EIP);
					telnet_printf("next\t%08X(%04X:%04X)  %s\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP, buffer);
					telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
				} else {
					telnet_printf("invalid parameter number\n");
				}
#ifdef ENABLE_DEBUG_LOG
			} else if(_stricmp(params[0], "TE") == 0) {
				telnet_printf("debug trace enabled\n");
				debug_trace = true;
			} else if(_stricmp(params[0], "TD") == 0) {
				telnet_printf("debug trace disabled\n");
				debug_trace = false;
#endif
			} else if(_stricmp(params[0], "T") == 0) {
				if(num == 1 || num == 2) {
					int steps = 1;
					if(num >= 2) {
						steps = debugger_get_val(params[1]);
					}
					
					telnet_command("\033[2l"); // key unlock
					while(steps-- > 0) {
						break_point.hit = rd_break_point.hit = wr_break_point.hit = in_break_point.hit = out_break_point.hit = int_break_point.hit = 0;
						now_going = false;
						now_suspended = false;
						
						while(!msdos_exit && !now_suspended) {
							if(telnet_disconnected()) {
								break;
							}
							Sleep(10);
						}
						dasm_seg = CPU_CS;
						dasm_ofs = CPU_EIP;
						dasm_adr = CPU_GET_NEXT_PC();
						
						telnet_set_color(TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
						debugger_dasm(buffer, sizeof(buffer), CPU_GET_PREV_PC(), CPU_PREV_EIP);
						telnet_printf("done\t%08X(%04X:%04X)  %s\n", CPU_GET_PREV_PC(), CPU_PREV_CS, CPU_PREV_EIP, buffer);
						
						telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
						debugger_regs_info(buffer);
						telnet_printf("%s", buffer);
						
						if(break_point.hit || rd_break_point.hit || wr_break_point.hit || in_break_point.hit || out_break_point.hit || int_break_point.hit || telnet_kbhit()) {
							break;
						}
					}
					telnet_command("\033[2h"); // key lock
					
					if(!(break_point.hit || rd_break_point.hit || wr_break_point.hit || in_break_point.hit || out_break_point.hit || int_break_point.hit)) {
						Sleep(100);
						if(!msdos_exit && !now_suspended) {
							telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
							telnet_printf("waiting until cpu is suspended...\n");
						}
					}
					while(!msdos_exit && !now_suspended) {
						if(telnet_disconnected()) {
							break;
						}
						Sleep(10);
					}
					if(break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): break point is hit\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP);
					} else if(rd_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): memory %04X:%04X was read at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						rd_break_point.table[rd_break_point.hit - 1].seg, rd_break_point.table[rd_break_point.hit - 1].ofs,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(wr_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): memory %04X:%04X was written at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						wr_break_point.table[wr_break_point.hit - 1].seg, wr_break_point.table[wr_break_point.hit - 1].ofs,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(in_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): port %04X was read at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						in_break_point.table[in_break_point.hit - 1].addr,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(out_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): port %04X was written at %04X:%04X\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP,
						out_break_point.table[out_break_point.hit - 1].addr,
						CPU_PREV_CS, CPU_PREV_EIP);
					} else if(int_break_point.hit) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): INT %02x", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP, int_break_point.table[int_break_point.hit - 1].int_num);
						if(int_break_point.table[int_break_point.hit - 1].ah_registered) {
							telnet_printf(" AH=%02x", int_break_point.table[int_break_point.hit - 1].ah);
						}
						if(int_break_point.table[int_break_point.hit - 1].al_registered) {
							telnet_printf(" AL=%02x", int_break_point.table[int_break_point.hit - 1].al);
						}
						telnet_printf(" is raised at %08X(%04X:%04X)\n", CPU_GET_PREV_PC(), CPU_PREV_CS, CPU_PREV_EIP);
					} else if(steps > 0) {
						telnet_set_color(TELNET_RED | TELNET_INTENSITY);
						telnet_printf("breaked at %08X(%04X:%04X): enter key was pressed\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP);
					}
					telnet_set_color(TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
					debugger_dasm(buffer, sizeof(buffer), CPU_GET_NEXT_PC(), CPU_EIP);
					telnet_printf("next\t%08X(%04X:%04X)  %s\n", CPU_GET_NEXT_PC(), CPU_CS, CPU_EIP, buffer);
					telnet_set_color(TELNET_RED | TELNET_GREEN | TELNET_BLUE | TELNET_INTENSITY);
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "Q") == 0) {
				break;
			} else if(_stricmp(params[0], "X") == 0) {
				debugger_process_info(buffer);
				telnet_printf("%s", buffer);
			} else if(_stricmp(params[0], ">") == 0) {
				if(num == 2) {
					if(fp_debugger != NULL) {
						fclose(fp_debugger);
						fp_debugger = NULL;
					}
					fp_debugger = fopen(params[1], "w");
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "<") == 0) {
				if(num == 2) {
					if(fi_debugger != NULL) {
						fclose(fi_debugger);
						fi_debugger = NULL;
					}
					fi_debugger = fopen(params[1], "r");
				} else {
					telnet_printf("invalid parameter number\n");
				}
			} else if(_stricmp(params[0], "?") == 0) {
				telnet_printf("D [<start> [<end>]] - dump memory\n");
				telnet_printf("E[{B,W,D}] <address> <list> - edit memory (byte,word,dword)\n");
				telnet_printf("EA <address> \"<value>\" - edit memory (ascii)\n");
				telnet_printf("I[{B,W,D}] <port> - input port (byte,word,dword)\n");
				telnet_printf("O[{B,W,D}] <port> <value> - output port (byte,word,dword)\n");
				
				telnet_printf("R - show registers\n");
				telnet_printf("R <reg> <value> - edit register\n");
#if defined(HAS_I386)
				telnet_printf("RX - show 32bit registers\n");
#endif
				telnet_printf("S <start> <end> <list> - search\n");
				telnet_printf("U [<start> [<end>]] - unassemble\n");
				telnet_printf("UT [<steps>] - unassemble trace\n");
				
				telnet_printf("H <value> <value> - hexadd\n");
				telnet_printf("N <filename> - name\n");
				telnet_printf("L [<range>] - load binary/hex file\n");
				telnet_printf("W <range> - write binary/hex file\n");
				
				telnet_printf("BP <address> - set breakpoint\n");
				telnet_printf("{R,W}BP <address> - set breakpoint (break at memory access)\n");
				telnet_printf("{I,O}BP <port> - set breakpoint (break at i/o access)\n");
				telnet_printf("INTBP <num> [<ah> [<al>]]- set breakpoint (break at interrupt)\n");
				telnet_printf("[{R,W,I,O,INT}]B{C,D,E} {*,<list>} - clear/disable/enable breakpoint(s)\n");
				telnet_printf("[{R,W,I,O,INT}]BL - list breakpoint(s)\n");
				
				telnet_printf("G - go (press enter key to break)\n");
				telnet_printf("G <address> - go and break at address\n");
				telnet_printf("P - trace one opcode (step over)\n");
				telnet_printf("T [<count>] - trace (step in)\n");
#ifdef ENABLE_DEBUG_LOG
				telnet_printf("TE - enable debug trace\n");
				telnet_printf("TD - disable debug trace\n");
#endif
				telnet_printf("Q - quit\n");
				telnet_printf("X - show dos process info\n");
#if defined(HAS_I386)
				telnet_printf("SELBASE <address> - show pm segment descriptor base\n");
				telnet_printf("GDTBASE - show gdt base\n");
				telnet_printf("IDTBASE - show idt base\n");
				telnet_printf("TRANS <address> - show translated address\n");
				telnet_printf("CR <n> - show CRn\n");
#endif
				
				telnet_printf("> <filename> - output logfile\n");
				telnet_printf("< <filename> - input commands from file\n");
				
				telnet_printf("<value> - hexa, decimal(%%d), ascii('a')\n");
				telnet_printf("<list> - <value> [<value> [<value> [...]]]\n");
			} else {
				telnet_printf("unknown command %s\n", params[0]);
			}
		}
	}
	if(fp_debugger != NULL) {
		fclose(fp_debugger);
		fp_debugger = NULL;
	}
	if(fi_debugger != NULL) {
		fclose(fi_debugger);
		fi_debugger = NULL;
	}
	now_debugging = now_going = now_suspended = force_suspend = false;
	closesocket(cli_socket);
}

const char *debugger_get_ttermpro_path()
{
	static char path[MAX_PATH] = {0};
	char *env = getenv("ProgramFiles");
	
	if(env != NULL) {
		my_snprintf(path, sizeof(path), "%s\\teraterm5\\ttermpro.exe", env);
		if(_access(path, 0) != 0) {
			my_snprintf(path, sizeof(path), "%s\\teraterm\\ttermpro.exe", env);
		}
	}
	return(path);
}

const char *debugger_get_ttermpro_x86_path()
{
	static char path[MAX_PATH] = {0};
	char *env = getenv("ProgramFiles(x86)");
	
	if(env != NULL) {
		my_snprintf(path, sizeof(path), "%s\\teraterm5\\ttermpro.exe", env);
		if(_access(path, 0) != 0) {
			my_snprintf(path, sizeof(path), "%s\\teraterm\\ttermpro.exe", env);
		}
	}
	return(path);
}

const char *debugger_get_putty_path()
{
	static char path[MAX_PATH] = {0};
	char *env = getenv("ProgramFiles");
	
	if(env != NULL) {
		my_snprintf(path, sizeof(path), "%s\\PuTTY\\putty.exe", env);
	}
	return(path);
}

const char *debugger_get_putty_x86_path()
{
	static char path[MAX_PATH] = {0};
	char *env = getenv("ProgramFiles(x86)");
	
	if(env != NULL) {
		my_snprintf(path, sizeof(path), "%s\\PuTTY\\putty.exe", env);
	}
	return(path);
}

const char *debugger_get_telnet_path()
{
	static char path[MAX_PATH] = {0};
	char *env = getenv("windir");
	
	if(env != NULL) {
#ifdef _WIN64
		my_snprintf(path, sizeof(path), "%s\\System32\\telnet.exe", env);
#else
		// prevent System32 is redirected to SysWOW64 in 32bit process on Windows x64
		my_snprintf(path, sizeof(path), "%s\\Sysnative\\telnet.exe", env);
#endif
	}
	return(path);
}

const char *debugger_get_telnet_x86_path()
{
	static char path[MAX_PATH] = {0};
	char *env = getenv("windir");
	
	if(env != NULL) {
#ifdef _WIN64
		my_snprintf(path, sizeof(path), "%s\\SysWOW64\\telnet.exe", env);
#else
		// System32 will be redirected to SysWOW64 in 32bit process on Windows x64
		my_snprintf(path, sizeof(path), "%s\\System32\\telnet.exe", env);
#endif
	}
	return(path);
}

DWORD WINAPI debugger_thread(LPVOID)
{
	WSADATA was_data;
	struct sockaddr_in svr_addr;
	struct sockaddr_in cli_addr;
	int cli_addr_len = sizeof(cli_addr);
	int port = 23;
	int bind_stat = SOCKET_ERROR;
	struct timeval timeout;
	
	WSAStartup(MAKEWORD(1,1), &was_data);
	
	if((svr_socket = socket(AF_INET, SOCK_STREAM, 0)) != INVALID_SOCKET) {
		memset(&svr_addr, 0, sizeof(svr_addr));
		svr_addr.sin_family = AF_INET;
		svr_addr.sin_addr.s_addr = htonl(INADDR_ANY);
		
		while(!msdos_exit && port < 10000) {
			svr_addr.sin_port = htons(port);
			if((bind_stat = bind(svr_socket, (struct sockaddr *)&svr_addr, sizeof(svr_addr))) == 0) {
				break;
			} else {
				port = (port == 23) ? 9000 : (port + 1);
			}
		}
		if(bind_stat == 0) {
			timeout.tv_sec = 1;
			timeout.tv_usec = 0;
			setsockopt(svr_socket, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));
			
			listen(svr_socket, 1);
			
			const char *path = NULL;
			char command[MAX_PATH] = {0};
			STARTUPINFOA si;
			PROCESS_INFORMATION pi;
			
			if((path = debugger_get_ttermpro_path()) != NULL && _access(path, 0) == 0) {
				my_snprintf(command, sizeof(command), "%s localhost:%d /T=1", path, port);
			} else if((path = debugger_get_ttermpro_x86_path()) != NULL && _access(path, 0) == 0) {
				my_snprintf(command, sizeof(command), "%s localhost:%d /T=1", path, port);
			} else if((path = debugger_get_putty_path()) != NULL && _access(path, 0) == 0) {
				my_snprintf(command, sizeof(command), "%s -telnet localhost %d", path, port);
			} else if((path = debugger_get_putty_x86_path()) != NULL && _access(path, 0) == 0) {
				my_snprintf(command, sizeof(command), "%s -telnet localhost %d", path, port);
			} else if((path = debugger_get_telnet_path()) != NULL && _access(path, 0) == 0) {
				my_snprintf(command, sizeof(command), "%s -t vt100 localhost %d", path, port);
			} else if((path = debugger_get_telnet_x86_path()) != NULL && _access(path, 0) == 0) {
				my_snprintf(command, sizeof(command), "%s -t vt100 localhost %d", path, port);
			}
			if(command[0] != '\0') {
				memset(&si, 0, sizeof(STARTUPINFOA));
				memset(&pi, 0, sizeof(PROCESS_INFORMATION));
				if(CreateProcessA(NULL, command, NULL, NULL, FALSE, CREATE_NEW_CONSOLE, NULL, NULL, &si, &pi)) {
					CloseHandle(pi.hThread);
					CloseHandle(pi.hProcess);
				}
			}
			
			while(!msdos_exit) {
				if((cli_socket = accept(svr_socket, (struct sockaddr *) &cli_addr, &cli_addr_len)) != INVALID_SOCKET) {
					u_long val = 1;
					ioctlsocket(cli_socket, FIONBIO, &val);
					debugger_main();
				}
			}
		}
	}
	WSACleanup();
	return(0);
}
#endif

/* ----------------------------------------------------------------------------
	main
---------------------------------------------------------------------------- */

BOOL WINAPI ctrl_handler(DWORD dwCtrlType)
{
	if(dwCtrlType == CTRL_BREAK_EVENT) {
		pcbios_clear_key_buffer();
		return TRUE;
	} else if(dwCtrlType == CTRL_C_EVENT) {
		return TRUE;
	} else if(dwCtrlType == CTRL_CLOSE_EVENT) {
		// this program will be terminated abnormally, do minimum end process
		exit_handler();
		exit(1);
	}
	return FALSE;
}

void exit_handler()
{
	if(temp_file_created) {
		MyDeleteFileA(temp_file_path);
		temp_file_created = false;
	}
	if(kbc_buffer != NULL) {
		delete kbc_buffer;
		kbc_buffer = NULL;
	}
#ifdef EXPORT_DEBUG_TO_FILE
	if(fp_debug_log != NULL) {
		fflush(fp_debug_log);
	}
#endif
	if(use_vt) {
		WriteConsoleA(hConOut, "\x1b[!p\x1b[0 q", 9, NULL, NULL);
		WriteConsoleA(hConOut, "\x1b[?1049l", 8, NULL, NULL);
	}
#ifdef SUPPORT_XMS
	msdos_xms_release();
#endif
#ifdef EXPORT_DEBUG_TO_FILE
	fflush(fp_debug_log);
#endif
	hardware_release();
	msdos_cleanup_pipe_files();
}

DWORD WINAPI vram_thread(LPVOID)
{
	while(!msdos_exit) {
		enter_vram_lock();
		if(vram_length != 0 && vram_length == vram_last_length) {
			vram_flush();
		}
		vram_last_length = vram_length;
		leave_vram_lock();
		// this is about half the maximum keyboard repeat rate - any
		// lower tends to be jerky, any higher misses updates
		Sleep(15);
	}
	return 0;
}

long get_section_in_exec_file(FILE *fp, const char *name)
{
	UINT8 header[0x400];
	
	long position = ftell(fp);
	fseek(fp, 0, SEEK_SET);
	fread(header, sizeof(header), 1, fp);
	fseek(fp, position, SEEK_SET);
	
	try {
		_IMAGE_DOS_HEADER *dosHeader = (_IMAGE_DOS_HEADER *)(header + 0);
		DWORD dwTopOfSignature = dosHeader->e_lfanew;
		DWORD dwTopOfCoffHeader = dwTopOfSignature + 4;
		_IMAGE_FILE_HEADER *coffHeader = (_IMAGE_FILE_HEADER *)(header + dwTopOfCoffHeader);
		DWORD dwTopOfOptionalHeader = dwTopOfCoffHeader + sizeof(_IMAGE_FILE_HEADER);
		DWORD dwTopOfFirstSectionHeader = dwTopOfOptionalHeader + coffHeader->SizeOfOptionalHeader;
		
		for(int i = 0; i < coffHeader->NumberOfSections; i++) {
			_IMAGE_SECTION_HEADER *sectionHeader = (_IMAGE_SECTION_HEADER *)(header + dwTopOfFirstSectionHeader + IMAGE_SIZEOF_SECTION_HEADER * i);
			if(memcmp(sectionHeader->Name, name, strlen(name)) == 0) {
				return(sectionHeader->PointerToRawData);
			}
		}
	} catch(...) {
	}
	return(0);
}

#if 0
bool is_started_from(const char *name)
{
	HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
	bool result = false;
	
	if(hSnapshot != INVALID_HANDLE_VALUE) {
		DWORD dwParentProcessID = 0;
		PROCESSENTRY32 pe32;
		pe32.dwSize = sizeof(PROCESSENTRY32);
		if(Process32First(hSnapshot, &pe32)) {
			do {
				if(pe32.th32ProcessID == GetCurrentProcessId()) {
					dwParentProcessID = pe32.th32ParentProcessID;
					break;
				}
			} while(Process32Next(hSnapshot, &pe32));
		}
		if(dwParentProcessID != 0) {
			HANDLE hProcess = OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ, FALSE, dwParentProcessID);
			if(hProcess != NULL) {
				char module_path[MAX_PATH];
				if(GetModuleFileNameExA(hProcess, NULL, module_path, MAX_PATH)) {
					char *module_name = my_strrchr(module_path, '\\');
					if(module_name) {
						result = (_stricmp(module_name + 1, name) == 0);
					}
				}
				CloseHandle(hProcess);
			}
		}
		CloseHandle(hSnapshot);
	}
	return(result);
}
#endif

bool is_started_from_console()
{
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	
	if(is_winxp_or_later) {
		HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
		if(hLibrary) {
			typedef DWORD (WINAPI *GetConsoleProcessListFunction)(LPDWORD lpdwProcessList, DWORD dwProcessCount);
			GetConsoleProcessListFunction lpfnGetConsoleProcessList;
			lpfnGetConsoleProcessList = reinterpret_cast<GetConsoleProcessListFunction>(::GetProcAddress(hLibrary, "GetConsoleProcessList"));
			if(lpfnGetConsoleProcessList) { // Windows XP or later
				DWORD dwProcessList[32];
				bool result = (lpfnGetConsoleProcessList(dwProcessList, 32) > 1);
				return(result);
			}
		}
	}
	if(GetConsoleScreenBufferInfo(hConOut, &csbi)) {
		// If cursor position is (0,0) then we may be launched in a separate console
		// Notice: a Windows NT 4 console window without scrollback and run with `cls && msdos.exe` can trigger this as well
		return !(csbi.dwCursorPosition.X == 0 && csbi.dwCursorPosition.Y == 0);
	}
	return false;
//	return is_started_from("cmd.exe") || is_started_from("powershell.exe");
}

BOOL is_greater_windows_version(DWORD dwMajorVersion, DWORD dwMinorVersion, WORD wServicePackMajor, WORD wServicePackMinor)
{
	HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
	BOOL bResult = FALSE;
	
	if(hLibrary) {
		typedef ULONGLONG (WINAPI* VerSetConditionMaskFunction)(ULONGLONG, DWORD, BYTE);
		typedef BOOL(WINAPI* VerifyVersionInfoFunction)(LPOSVERSIONINFOEXA, DWORD, DWORDLONG);
		
		VerSetConditionMaskFunction lpfnVerSetConditionMask = reinterpret_cast<VerSetConditionMaskFunction>(::GetProcAddress(hLibrary, "VerSetConditionMask"));
		VerifyVersionInfoFunction lpfnVerifyVersionInfoA = reinterpret_cast<VerifyVersionInfoFunction>(::GetProcAddress(hLibrary, "VerifyVersionInfoA"));
		
		if(lpfnVerSetConditionMask && lpfnVerifyVersionInfoA) { // Windows 2000 or later
			// https://msdn.microsoft.com/en-us/library/windows/desktop/ms725491(v=vs.85).aspx
			OSVERSIONINFOEXA osvi;
			DWORDLONG dwlConditionMask = 0;
			int op = VER_GREATER_EQUAL;
			
			// Initialize the OSVERSIONINFOEXA structure.
			ZeroMemory(&osvi, sizeof(OSVERSIONINFOEXA));
			osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOEXA);
			osvi.dwMajorVersion = dwMajorVersion;
			osvi.dwMinorVersion = dwMinorVersion;
			osvi.wServicePackMajor = wServicePackMajor;
			osvi.wServicePackMinor = wServicePackMinor;
			
			// Initialize the condition mask.
			#define MY_VER_SET_CONDITION(_m_,_t_,_c_) ((_m_)=lpfnVerSetConditionMask((_m_),(_t_),(_c_)))
			
			MY_VER_SET_CONDITION( dwlConditionMask, VER_MAJORVERSION, op );
			MY_VER_SET_CONDITION( dwlConditionMask, VER_MINORVERSION, op );
			MY_VER_SET_CONDITION( dwlConditionMask, VER_SERVICEPACKMAJOR, op );
			MY_VER_SET_CONDITION( dwlConditionMask, VER_SERVICEPACKMINOR, op );
			
			// Perform the test.
			bResult = lpfnVerifyVersionInfoA(&osvi, VER_MAJORVERSION | VER_MINORVERSION | VER_SERVICEPACKMAJOR | VER_SERVICEPACKMINOR, dwlConditionMask);
			return(bResult);
		}
		
		typedef BOOL (WINAPI* GetVersionExAFunction)(LPOSVERSIONINFOA);
		GetVersionExAFunction lpfnGetVersionExA = reinterpret_cast<GetVersionExAFunction>(::GetProcAddress(hLibrary, "GetVersionExA"));
		
		if(lpfnGetVersionExA) { // Windows NT 3.5 or later
			OSVERSIONINFOA osvi;
			osvi.dwOSVersionInfoSize = sizeof(OSVERSIONINFOA);
			if(lpfnGetVersionExA(&osvi)) {
				if(osvi.dwPlatformId != VER_PLATFORM_WIN32_NT) {
					bResult = FALSE;
				} else if(osvi.dwMajorVersion > dwMajorVersion) {
					bResult = TRUE;
				} else if(osvi.dwMajorVersion < dwMajorVersion) {
					bResult = FALSE;
				} else if(osvi.dwMinorVersion > dwMinorVersion) {
					bResult = TRUE;
				} else if(osvi.dwMinorVersion < dwMinorVersion) {
					bResult = FALSE;
				}
			}
			return(bResult);
		}
	}
	
	// Windows NT 3.1 fallback (GetVersionExA does not exist)
	DWORD dwVer = GetVersion();
	if((dwVer & 0x80000000) == 0) { // Windows NT
		DWORD major = (DWORD)(LOBYTE(LOWORD(dwVer)));
		DWORD minor = (DWORD)(HIBYTE(LOWORD(dwVer)));
		if(major > dwMajorVersion || (major == dwMajorVersion && minor >= dwMinorVersion)) {
			bResult = TRUE;
		}
	}
	return(bResult);
}

HWND get_console_window_handle()
{
	static HWND hwndFound = 0;
	
	if(hwndFound == 0 && is_win2k_or_later) {
		HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
		if(hLibrary) {
			typedef HWND (WINAPI* GetConsoleWindowFunction)(VOID);
			GetConsoleWindowFunction lpfnGetConsoleWindow = reinterpret_cast<GetConsoleWindowFunction>(::GetProcAddress(hLibrary, "GetConsoleWindow"));
			if(lpfnGetConsoleWindow) {
				hwndFound = lpfnGetConsoleWindow();
			}
		}
	}
	if(hwndFound == 0) {
		// https://support.microsoft.com/en-us/help/124103/how-to-obtain-a-console-window-handle-hwnd
		wchar_t wcNewWindowTitle[1024];
		wchar_t wcOldWindowTitle[1024];
		
		if(!GetConsoleTitleW(wcOldWindowTitle, 1024)) {
			wcOldWindowTitle[0] = L'\0';
		}
		wsprintfW(wcNewWindowTitle, L"%u/%u", timeGetTime(), GetCurrentProcessId());
		if(SetConsoleTitleW(wcNewWindowTitle)) {
			for(int i = 0; i < 10 && hwndFound == 0; i++) {
				Sleep(10);
				hwndFound = FindWindowW(L"ConsoleWindowClass", wcNewWindowTitle);
			}
			if(wcOldWindowTitle[0]) {
				SetConsoleTitleW(wcOldWindowTitle);
			}
		}
	}
	return hwndFound;
}

HDC get_console_window_device_context()
{
	return GetDC(get_console_window_handle());
}

#ifdef LANG_BRAZILIAN
#undef LANG_BRAZILIAN
#endif
#define LANG_BRAZILIAN MAKELANGID(LANG_PORTUGUESE, SUBLANG_PORTUGUESE_BRAZILIAN)

#ifdef LANG_TAIWANESE
#undef LANG_TAIWANESE
#endif
#define LANG_TAIWANESE MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_TRADITIONAL)

#ifdef SUBLANG_CHINESE_TAIWANESE_IBM5550
#undef SUBLANG_CHINESE_TAIWANESE_IBM5550
#endif
#define SUBLANG_CHINESE_TAIWANESE_IBM5550 0x1f

#ifdef LANG_TAIWANESE_IBM5550
#undef LANG_TAIWANESE_IBM5550
#endif
#define LANG_TAIWANESE_IBM5550 MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_TAIWANESE_IBM5550)

USHORT get_message_lang()
{
	if(active_code_page == 932) {
		return LANG_JAPANESE;
	} else if(active_code_page == 949) {
		return LANG_KOREAN;
	} else if(active_code_page == 936) {
		return LANG_CHINESE;
	} else if(active_code_page == 950) {
		return LANG_TAIWANESE;
	} else if(active_code_page == 938) {
		return LANG_TAIWANESE_IBM5550;
	} else if(active_code_page == 850 || active_code_page == 860 || active_code_page == 865) {
		LANGID langID = GetUserDefaultLangID();
		switch(PRIMARYLANGID(langID)) {
		case LANG_FRENCH:
			return LANG_FRENCH;
		case LANG_GERMAN:
			return LANG_GERMAN;
		case LANG_ITALIAN:
			return LANG_ITALIAN;
		case LANG_DUTCH:
			return LANG_DUTCH;
		case LANG_DANISH:
			return LANG_DANISH;
		case LANG_SWEDISH:
			return LANG_SWEDISH;
		case LANG_FINNISH:
			return LANG_FINNISH;
		case LANG_SPANISH:
			return LANG_SPANISH;
		case LANG_PORTUGUESE:
			if(SUBLANGID(langID) == SUBLANG_PORTUGUESE_BRAZILIAN) {
				return LANG_BRAZILIAN;
			}
			return LANG_PORTUGUESE;
		}
	} else if(active_code_page == 866) {
		LANGID langID = GetUserDefaultLangID();
		switch(PRIMARYLANGID(langID)) {
		case LANG_RUSSIAN:
			return LANG_RUSSIAN;
		}
	}
	return LANG_ENGLISH;
}

void set_default_console_font_info(CONSOLE_FONT_INFOEX *fi)
{
	fi->cbSize = sizeof(CONSOLE_FONT_INFOEX);
	fi->nFont = 0;
	fi->dwFontSize.X = 8;
	fi->dwFontSize.Y = 18;
	fi->FontFamily = 0;
	fi->FontWeight = 400;
	my_wcscpy_s(fi->FaceName, LF_FACESIZE, L"Terminal");
}

bool get_console_font_info(CONSOLE_FONT_INFOEX *fi)
{
	if(use_vt) {
		return false;
	}
	bool result = false;
	
	set_default_console_font_info(fi);
	
	if(is_vista_or_later) {
		HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
		if(hLibrary) {
			typedef BOOL (WINAPI* GetCurrentConsoleFontExFunction)(HANDLE, BOOL, PCONSOLE_FONT_INFOEX);
			GetCurrentConsoleFontExFunction lpfnGetCurrentConsoleFontEx = reinterpret_cast<GetCurrentConsoleFontExFunction>(::GetProcAddress(hLibrary, "GetCurrentConsoleFontEx"));
			if(lpfnGetCurrentConsoleFontEx) {
				if(lpfnGetCurrentConsoleFontEx(hConOut, FALSE, fi)) {
//					if(is_started_from("cmd.exe")) {
						// GetCurrentConsoleFontEx sets font name in fi->FaceName with UNICODE wide char
						// But SetCurrentConsoleFontEx seems to request fi->FaceName contains font name with ANSI multi byte char code (why?)
						char mbs[LF_FACESIZE];
						WideCharToMultiByte(CP_THREAD_ACP, 0, fi->FaceName, (int)wcslen(fi->FaceName) + 1, mbs, LF_FACESIZE,NULL,NULL);
						// mbstowcs() depends on locale settings, so I don't use it
						for(int i = 0; i < LF_FACESIZE; i++) {
							fi->FaceName[i] = (WCHAR)(UINT8)mbs[i];
							if(mbs[i] == '\0') break;
						}
//						mbstowcs(fi->FaceName, mbs, LF_FACESIZE);
//					}
					result = true;
				}
			}
		}
	} else if(is_winxp_or_later) {
		HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
		if(hLibrary) {
			typedef BOOL (WINAPI* GetCurrentConsoleFontFunction)(HANDLE, BOOL, PCONSOLE_FONT_INFO);
			GetCurrentConsoleFontFunction lpfnGetCurrentConsoleFont = reinterpret_cast<GetCurrentConsoleFontFunction>(::GetProcAddress(hLibrary, "GetCurrentConsoleFont"));
			if(lpfnGetCurrentConsoleFont) { // Windows XP or later
				CONSOLE_FONT_INFO fi_tmp;
				if(lpfnGetCurrentConsoleFont(hConOut, FALSE, &fi_tmp)) {
					fi->nFont = fi_tmp.nFont;
					fi->dwFontSize.X = fi_tmp.dwFontSize.X;
					fi->dwFontSize.Y = fi_tmp.dwFontSize.Y;
					result = true;
				}
			}
		}
	}
	if(!result) {
		CONSOLE_SCREEN_BUFFER_INFO csbi;
		RECT rect;
		if(GetConsoleScreenBufferInfo(hConOut, &csbi) && GetClientRect(get_console_window_handle(), &rect)) {
			int cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
			int rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
			fi->dwFontSize.X = rect.right / cols;
			fi->dwFontSize.Y = rect.bottom / rows;
			result = true;
		}
	}
	return(result);
}

bool set_console_font_info(CONSOLE_FONT_INFOEX *fi)
{
	if(use_vt) {
		return false;
	}
	// http://d.hatena.ne.jp/aharisu/20090427/1240852598
	bool result = false;
	HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
	
	if(hLibrary) {
		if(is_vista_or_later) {
			typedef BOOL (WINAPI* SetCurrentConsoleFontExFunction)(HANDLE, BOOL, PCONSOLE_FONT_INFOEX);
			typedef BOOL (WINAPI* GetCurrentConsoleFontExFunction)(HANDLE, BOOL, PCONSOLE_FONT_INFOEX);
			SetCurrentConsoleFontExFunction lpfnSetCurrentConsoleFontEx = reinterpret_cast<SetCurrentConsoleFontExFunction>(::GetProcAddress(hLibrary, "SetCurrentConsoleFontEx"));
			GetCurrentConsoleFontExFunction lpfnGetCurrentConsoleFontEx = reinterpret_cast<GetCurrentConsoleFontExFunction>(::GetProcAddress(hLibrary, "GetCurrentConsoleFontEx"));
			if(lpfnSetCurrentConsoleFontEx && lpfnGetCurrentConsoleFontEx) {
				if(lpfnSetCurrentConsoleFontEx(hConOut, FALSE, fi)) {
					CONSOLE_FONT_INFOEX fi_tmp;
					if(get_console_font_info(&fi_tmp)) {
						if(wcscmp(fi->FaceName, fi_tmp.FaceName) == 0 && fi->dwFontSize.X == fi_tmp.dwFontSize.X && fi->dwFontSize.Y == fi_tmp.dwFontSize.Y) {
							result = true;
						}
					}
				}
			}
		} else {
			typedef BOOL (WINAPI* GetConsoleFontInfoFunction)(HANDLE, BOOL, DWORD, PCONSOLE_FONT_INFO);
			typedef DWORD (WINAPI* GetNumberOfConsoleFontsFunction)(VOID);
			typedef COORD (WINAPI* GetConsoleFontSizeFunction)(HANDLE, DWORD);
			typedef BOOL (WINAPI* SetConsoleFontFunction)(HANDLE, DWORD);
			typedef BOOL (WINAPI* GetCurrentConsoleFontFunction)(HANDLE, BOOL, PCONSOLE_FONT_INFO);
			
			GetConsoleFontInfoFunction lpfnGetConsoleFontInfo = reinterpret_cast<GetConsoleFontInfoFunction>(::GetProcAddress(hLibrary, "GetConsoleFontInfo"));
			GetNumberOfConsoleFontsFunction lpfnGetNumberOfConsoleFonts = reinterpret_cast<GetNumberOfConsoleFontsFunction>(::GetProcAddress(hLibrary, "GetNumberOfConsoleFonts"));
			GetConsoleFontSizeFunction lpfnGetConsoleFontSize = reinterpret_cast<GetConsoleFontSizeFunction>(::GetProcAddress(hLibrary, "GetConsoleFontSize"));
			SetConsoleFontFunction lpfnSetConsoleFont = reinterpret_cast<SetConsoleFontFunction>(::GetProcAddress(hLibrary, "SetConsoleFont"));
			GetCurrentConsoleFontFunction lpfnGetCurrentConsoleFont = reinterpret_cast<GetCurrentConsoleFontFunction>(::GetProcAddress(hLibrary, "GetCurrentConsoleFont"));
			
			if(lpfnGetConsoleFontInfo && lpfnGetNumberOfConsoleFonts && lpfnSetConsoleFont) { // Windows 2000 or later
				DWORD dwFontNum = lpfnGetNumberOfConsoleFonts();
				if(dwFontNum) {
					CONSOLE_SCREEN_BUFFER_INFO csbi;
					RECT rect;
					GetConsoleScreenBufferInfo(hConOut, &csbi);
					int cols = csbi.srWindow.Right - csbi.srWindow.Left + 1;
					int rows = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
					
					CONSOLE_FONT_INFO* fonts = (CONSOLE_FONT_INFO*)malloc(sizeof(CONSOLE_FONT_INFO) * dwFontNum);
					if(fonts) {
						lpfnGetConsoleFontInfo(hConOut, FALSE, dwFontNum, fonts);
						
						for(int i = 0; i < dwFontNum; i++) {
							fonts[i].dwFontSize = lpfnGetConsoleFontSize(hConOut, fonts[i].nFont);
							if(fonts[i].dwFontSize.X == fi->dwFontSize.X && fonts[i].dwFontSize.Y == fi->dwFontSize.Y) {
								if(lpfnSetConsoleFont(hConOut, fonts[i].nFont)) {
									if(is_winxp_or_later && lpfnGetCurrentConsoleFont) { // Windows XP or later
										CONSOLE_FONT_INFO fi_tmp;
										if(lpfnGetCurrentConsoleFont(hConOut, FALSE, &fi_tmp)) {
											if(fonts[i].dwFontSize.X == fi_tmp.dwFontSize.X && fonts[i].dwFontSize.Y == fi_tmp.dwFontSize.Y) {
												result = true;
												break;
											}
										}
									} else {
										Sleep(10);
										if(GetClientRect(get_console_window_handle(), &rect)) {
											if(fonts[i].dwFontSize.X * cols == rect.right && fonts[i].dwFontSize.Y * rows == rect.bottom) {
												result = true;
												break;
											}
										}
									}
								}
							}
						}
						free(fonts);
					}
				}
			}
		}
	}
	restore_console_font = true;
	return(result);
}

bool set_console_font_size(int width, int height)
{
	if(use_vt) {
		return false;
	}
	if(is_win10_or_later && active_code_page == 932) {
		set_default_console_font_info(&fi_new);
	}
	fi_new.dwFontSize.X = width;
	fi_new.dwFontSize.Y = height;
	
	if(!set_console_font_info(&fi_new)) {
		if(is_win10_or_later && active_code_page == 932) {
			set_default_console_font_info(&fi_new);
			set_console_font_info(&fi_new);
		}
		return(false);
	}
	return(true);
}

bool is_cursor_blink_off()
{
	static int result = -1;
	HKEY hKey;
	char chData[64];
	DWORD dwSize = sizeof(chData);
	
	if(result == -1) {
		result = 0;
		if(RegOpenKeyExA(HKEY_CURRENT_USER, "Control Panel\\Desktop", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
			if(RegQueryValueExA(hKey, "CursorBlinkRate", NULL, NULL, (LPBYTE)chData, &dwSize) == ERROR_SUCCESS) {
				if(strncmp(chData, "-1", 2) == 0) {
					result = 1;
				}
			}
			RegCloseKey(hKey);
		}
	}
	return(result != 0);
}

void hit_key(BYTE bVirtualKey)
{
	BYTE bScanCode = MapVirtualKey(bVirtualKey, 0);
	keybd_event(bVirtualKey, bScanCode, 0, 0);
	keybd_event(bVirtualKey, bScanCode, KEYEVENTF_KEYUP, 0);
}

BOOL get_ime_open_status()
{
	if(use_vt)
		return FALSE;
	HWND hWnd = MyImmGetDefaultIMEWnd(get_console_window_handle());
	
	if(hWnd != NULL) {
		return (SendMessageA(hWnd, WM_IME_CONTROL, IMC_GETOPENSTATUS, 0) != 0);
	}
	return FALSE;
}

void set_ime_open_status(BOOL value)
{
	if(use_vt)
		return;
	HWND hWnd = MyImmGetDefaultIMEWnd(get_console_window_handle());
	
	if(hWnd != NULL) {
		SendMessageA(hWnd, WM_IME_CONTROL, IMC_SETOPENSTATUS, value);
	}
}

#if 0
DWORD get_ime_conversion_mode()
{
	HWND hWnd = MyImmGetDefaultIMEWnd(get_console_window_handle());
	
	if(hWnd != NULL) {
		hit_key(0); // update conversion mode
		return SendMessageA(hWnd, WM_IME_CONTROL, IMC_GETCONVERSIONMODE, 0);
	}
	return 0;
}

void set_ime_conversion_mode(DWORD value)
{
	HWND hWnd = MyImmGetDefaultIMEWnd(get_console_window_handle());
	
	if(hWnd != NULL) {
		SendMessageA(hWnd, WM_IME_CONTROL, IMC_SETCONVERSIONMODE, value);
	}
}
#endif

void get_sio_port_numbers()
{
	HMODULE hLibrary = LoadLibraryA("Setupapi.dll");
	if(hLibrary) {
		typedef HDEVINFO (WINAPI* SetupDiGetClassDevsAFunction)(CONST GUID*, PCSTR, HWND, DWORD);
		typedef BOOL (WINAPI* SetupDiEnumDeviceInfoFunction)(HDEVINFO, DWORD, PSP_DEVINFO_DATA);
		typedef HKEY (WINAPI* SetupDiOpenDevRegKeyFunction)(HDEVINFO, PSP_DEVINFO_DATA, DWORD, DWORD, DWORD, REGSAM);
		typedef BOOL (WINAPI* SetupDiDestroyDeviceInfoListFunction)(HDEVINFO);
		
		SetupDiGetClassDevsAFunction lpfnSetupDiGetClassDevsA = reinterpret_cast<SetupDiGetClassDevsAFunction>(::GetProcAddress(hLibrary, "SetupDiGetClassDevsA"));
		SetupDiEnumDeviceInfoFunction lpfnSetupDiEnumDeviceInfo = reinterpret_cast<SetupDiEnumDeviceInfoFunction>(::GetProcAddress(hLibrary, "SetupDiEnumDeviceInfo"));
		SetupDiOpenDevRegKeyFunction lpfnSetupDiOpenDevRegKey = reinterpret_cast<SetupDiOpenDevRegKeyFunction>(::GetProcAddress(hLibrary, "SetupDiOpenDevRegKey"));
		SetupDiDestroyDeviceInfoListFunction lpfnSetupDiDestroyDeviceInfoList = reinterpret_cast<SetupDiDestroyDeviceInfoListFunction>(::GetProcAddress(hLibrary, "SetupDiDestroyDeviceInfoList"));
		
		if(lpfnSetupDiGetClassDevsA && lpfnSetupDiEnumDeviceInfo && lpfnSetupDiOpenDevRegKey) {
			SP_DEVINFO_DATA DeviceInfoData = {sizeof(SP_DEVINFO_DATA)};
			HDEVINFO hDevInfo = 0;
			HKEY hKey = 0;
#ifdef _MSC_VC6
			GUID GUID_DEVINTERFACE_COMPORT = {0x86e0d1e0L, 0x8089, 0x11d0, {0x9c, 0xe4, 0x08, 0x00, 0x3e, 0x30, 0x1f, 0x73}};
#endif
			if((hDevInfo = lpfnSetupDiGetClassDevsA(&GUID_DEVINTERFACE_COMPORT, NULL, NULL, (DIGCF_PRESENT | DIGCF_DEVICEINTERFACE))) != INVALID_HANDLE_VALUE && hDevInfo != 0) {
				for(int i = 0; lpfnSetupDiEnumDeviceInfo(hDevInfo, i, &DeviceInfoData); i++) {
					if((hKey = lpfnSetupDiOpenDevRegKey(hDevInfo, &DeviceInfoData, DICS_FLAG_GLOBAL, 0, DIREG_DEV, KEY_QUERY_VALUE)) != INVALID_HANDLE_VALUE) {
						char chData[256];
						DWORD dwType = 0;
						DWORD dwSize = sizeof(chData);
						int port_number = 0;
						
						if(RegQueryValueExA(hKey, "PortName", NULL, &dwType, (BYTE *)chData, &dwSize) == ERROR_SUCCESS) {
							if(_strnicmp(chData, "COM", 3) == 0) {
								port_number = atoi(chData + 3);
							}
						}
						RegCloseKey(hKey);
						
						if(port_number != 0 &&
						   sio_port_number[0] != port_number && sio_port_number[1] != port_number &&
						   sio_port_number[2] != port_number && sio_port_number[3] != port_number) {
							for(int j = 0; j < 4; j++) {
								if(sio_port_number[j] == 0) {
									sio_port_number[j] = port_number;
									break;
								}
							}
						}
						if(sio_port_number[0] != 0 && sio_port_number[1] != 0 && sio_port_number[2] != 0 && sio_port_number[3] != 0) {
							break;
						}
					}
				}
				if(lpfnSetupDiDestroyDeviceInfoList) {
					lpfnSetupDiDestroyDeviceInfoList(hDevInfo);
				}
			}
		}
		FreeLibrary(hLibrary);
	} else {
		// Fallback for Windows NT 3.x (without Setupapi.dll)
		HKEY hKey = 0;
		if(RegOpenKeyExA(HKEY_LOCAL_MACHINE, "HARDWARE\\DEVICEMAP\\SERIALCOMM", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
			for(DWORD i = 0; ; i++) {
				char valName[256], chData[256];
				DWORD valNameSize = sizeof(valName), dataSize = sizeof(chData), dwType = 0;
				if(RegEnumValueA(hKey, i, valName, &valNameSize, NULL, &dwType, (BYTE *)chData, &dataSize) != ERROR_SUCCESS) {
					break;
				}
				if(dwType == REG_SZ && _strnicmp(chData, "COM", 3) == 0) {
					int port_number = atoi(chData + 3);
					if(port_number != 0 &&
					   sio_port_number[0] != port_number && sio_port_number[1] != port_number &&
					   sio_port_number[2] != port_number && sio_port_number[3] != port_number) {
						for(int j = 0; j < 4; j++) {
							if(sio_port_number[j] == 0) {
								sio_port_number[j] = port_number;
								break;
							}
						}
					}
				}
				if(sio_port_number[0] != 0 && sio_port_number[1] != 0 && sio_port_number[2] != 0 && sio_port_number[3] != 0) {
					break;
				}
			}
			RegCloseKey(hKey);
		}
	}
}

void switch_alt_buffer()
{
	if(use_vt) {
		WriteConsoleA(hConOut, "\x1b[?1049h", 8, NULL, NULL);
		alt_buffer = true;
	}
}

#define IS_NUMERIC(c) ((c) >= '0' && (c) <= '9')

int main(int argc, char *argv[], char *envp[])
{
	is_nt_40_or_later = is_greater_windows_version( 4, 0, 0, 0);
	is_win2k_or_later = is_greater_windows_version( 5, 0, 0, 0);
	is_winxp_or_later = is_greater_windows_version( 5, 1, 0, 0);
	is_xp_64_or_later = is_greater_windows_version( 5, 2, 0, 0);
	is_vista_or_later = is_greater_windows_version( 6, 0, 0, 0);
	is_win10_or_later = is_greater_windows_version(10, 0, 0, 0);
#ifdef _WIN64
	is_windows_x64 = TRUE;
#else
	MyIsWow64Process(GetCurrentProcess(), &is_windows_x64);
#endif
	
	use_service_thread = use_vram_thread = is_win2k_or_later;
	
#ifdef USE_ACTIVE_CP_TO_FILE_APIS
	uCodePageOEM = GetOEMCP();
#endif
	input_cp = get_input_code_page();
	output_cp = get_output_code_page();
	multibyte_cp = get_multibyte_code_page();
	
	active_code_page = console_code_page = input_cp;
	system_code_page = multibyte_cp;
	
	bool started_from_console = is_started_from_console();
	int arg_offset = 0;
	int env_size_option = 0;
	int standard_env = 0;
	int msdos_path_only = 0;
	int buf_width = 0, buf_height = 0;
	bool get_console_buffer_success = false;
	bool get_console_cursor_success = false;
	bool get_console_font_success = false;
	bool screen_size_changed = false;
	
	char dummy_argv_0[] = "msdos.exe";
	char dummy_argv_1[MAX_PATH];
	char *dummy_argv[256] = {dummy_argv_0, dummy_argv_1, 0};
	char new_exec_file[MAX_PATH];
	bool convert_cmd_file = false;
	unsigned int code_page = 0;
	bool set_code_page = false;
	unsigned int old_error_mode = 0;
	
	char path[MAX_PATH], full[MAX_PATH], *name = NULL;

	glyph_char = active_code_page == 437;
	if(is_win10_or_later) use_vt = true;
	
	if(!is_win2k_or_later) {
		old_error_mode = SetErrorMode(SEM_FAILCRITICALERRORS);
	}
	if(MyGetModuleFileNameA(NULL, path, MAX_PATH) != 0) {
		MyGetFullPathNameA(path, MAX_PATH, full, &name);
	}
	if(name != NULL && _stricmp(name, "msdos.exe") != 0) {
		// check if command file is embedded to this execution file
		// if this execution file name is msdos.exe, don't check
		FILE* fp = my_fopen(full, "rb");
		long offset = get_section_in_exec_file(fp, ".msdos");
		if(offset != 0) {
			UINT8 buffer[29];
			fseek(fp, offset, SEEK_SET);
			fread(buffer, sizeof(buffer), 1, fp);
			
			// restore flags
			stay_busy           = ((buffer[0] & 0x01) != 0);
			no_windows          = ((buffer[0] & 0x02) != 0);
			env_size_option     = buffer[15] | (buffer[16] << 8);
			standard_env        = ((buffer[0] & 0x04) != 0);
			msdos_path_only     = ((buffer[1] & 0x40) != 0);
			ignore_illegal_insn = ((buffer[0] & 0x08) != 0);
			limit_max_memory    = ((buffer[0] & 0x10) != 0);
			if((buffer[0] & 0x20) != 0) {
				get_sio_port_numbers();
			}
			sio_dsr_flow_ctrl = ((buffer[0] & 0x40) != 0);
			sio_cts_flow_ctrl = ((buffer[0] & 0x80) != 0);
			if((buffer[1] & 0x01) != 0) {
				UMB_TOP = EMS_TOP + EMS_SIZE;
				support_ems = true;
			}
#ifdef SUPPORT_XMS
			support_xms = ((buffer[1] & 0x02) != 0);
#endif
			ansi_sys = ((buffer[1] & 0x04) != 0);
			box_line = ((buffer[1] & 0x08) != 0);
			hide_cursor = ((buffer[1] & 0x10) != 0);
#if defined(HAS_I286) || defined(HAS_I386)
			load_dpmi_host = ((buffer[1] & 0x20) != 0);
#endif			
			if((buffer[2] != 0 || buffer[3] != 0) && (buffer[4] != 0 || buffer[5] != 0)) {
				buf_width  = buffer[2] | (buffer[3] << 8);
				buf_height = buffer[4] | (buffer[5] << 8);
			}
			if(buffer[6] != 0) {
				dos_major_version = true_major_version = buffer[6];
				dos_minor_version = true_minor_version = buffer[7];
				dos_version_specified = true;
			}
			if(buffer[8] != 0) {
				win_major_version = buffer[8];
				win_minor_version = buffer[9];
			}
			if((code_page = buffer[10] | (buffer[11] << 8)) != 0) {
				set_code_page = true;
			}
			if(buffer[12] != 0) {
				max_files = buffer[12];
			}
			if((buffer[13] & 0x0f) >= VIDEO_CARD_MDA && (buffer[13] & 0x0f) <= VIDEO_CARD_VGA) {
				video_card_type = buffer[13] & 0x0f;
			}
			if(((buffer[13] >> 4) & 0x07) >= PRINTER_NONE && ((buffer[13] >> 4) & 0x07) <= PRINTER_PIPE) {
				printer_type = (buffer[13] >> 4) & 0x07;
			}
			enable_sjis2jis = ((buffer[13] & 0x80) != 0);
#if defined(HAS_I286) || defined(HAS_I386)
			MAX_MEM = (UINT32)buffer[14] << 20;
#endif
			
			int devices_len = buffer[17] | (buffer[18] << 8);
			int dpmi_host_path_len = buffer[19] | (buffer[20] << 8);
			int dpmi_host_opt_len  = buffer[21] | (buffer[22] << 8);
			int title_len = buffer[23];
			int name_len = buffer[24];
			int file_len = buffer[25] | (buffer[26] << 8) | (buffer[27] << 16) | (buffer[28] << 24);
			
			// restore devices to load
			if(devices_len) {
				fread(devices_to_load, devices_len, 1, fp);
			}
			// restore dpmi host
			if(dpmi_host_path_len) {
				fread(dpmi_host_path, dpmi_host_path_len, 1, fp);
			}
			if(dpmi_host_opt_len) {
				fread(dpmi_host_opt , dpmi_host_opt_len,  1, fp);
			}
			if(title_len) {
				title = (char *)malloc(title_len + 1);
				fread(title, title_len, 1, fp);
				title[title_len] = 0;
			}
			
			// restore command file name
			memset(dummy_argv_1, 0, sizeof(dummy_argv_1));
			fread(dummy_argv_1, name_len, 1, fp);
			
			if(name_len != 0 && my_access(dummy_argv_1, 0) == 0) {
				// if original command file exists, create a temporary file name
				if(MyGetTempFileNameA(".", "DOS", 0, dummy_argv_1) != 0) {
					// create a temporary command file in the current director
					MyDeleteFileA(dummy_argv_1);
				} else {
					// create a temporary command file in the temporary folder
					GetTempPathA(MAX_PATH, path);
					if(MyGetTempFileNameA(path, "DOS", 0, dummy_argv_1) != 0) {
						MyDeleteFileA(dummy_argv_1);
					} else {
						my_snprintf(dummy_argv_1, sizeof(dummy_argv_1), "%s$DOSPRG$.TMP", path);
					}
				}
				// check the command file type
				fread(buffer, 2, 1, fp);
				fseek(fp, -2, SEEK_CUR);
				if(memcmp(buffer, "MZ", 2) != 0) {
					memcpy(dummy_argv_1 + strlen(dummy_argv_1) - 4, ".COM", 4);
				} else {
					memcpy(dummy_argv_1 + strlen(dummy_argv_1) - 4, ".EXE", 4);
				}
			}
			
			// restore command file
			FILE* fo = my_fopen(dummy_argv_1, "wb");
			for(int i = 0; i < file_len; i++) {
				fputc(fgetc(fp), fo);
			}
			fclose(fo);
			
			MyGetFullPathNameA(dummy_argv_1, sizeof(dummy_argv_1), temp_file_path, NULL);
			temp_file_created = true;
			MySetFileAttributesA(temp_file_path, FILE_ATTRIBUTE_HIDDEN);
			
			// adjust argc/argv
			for(int i = 1; i < argc && (i + 1) < 256; i++) {
				dummy_argv[i + 1] = argv[i];
			}
			argc++;
			argv = dummy_argv;
		}
		fclose(fp);
	}
	for(int i = 1; i < argc; i++) {
		if(_strnicmp(argv[i], "-b", 2) == 0) {
			stay_busy = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-c", 2) == 0) {
			if(argv[i][2] != '\0') {
				my_strcpy_s(new_exec_file, sizeof(new_exec_file), &argv[i][2]);
			} else {
				my_strcpy_s(new_exec_file, sizeof(new_exec_file), "new_exec_file.exe");
			}
			convert_cmd_file = true;
			arg_offset++;
#ifdef SUPPORT_NP21W_PRINTER
		} else if(_strnicmp(argv[i], "-pd", 3) == 0) {
			printer_type = PRINTER_LPT1;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-pe", 3) == 0) {
			printer_type = PRINTER_ESCP;
			arg_offset++;
#ifdef SUPPORT_PRINT_PR201
		} else if(_strnicmp(argv[i], "-pp", 3) == 0) {
			printer_type = PRINTER_PCPR201;
			arg_offset++;
#endif
#ifdef SUPPORT_NAMED_PIPE
		} else if(_strnicmp(argv[i], "-pn", 3) == 0) {
			printer_type = PRINTER_PCPR201;
			_tcscpy_s(pipename, array_length(pipename), &argv[i][3]);
			TCHAR *ptr = _tcschr(pipename, _T(','));
			if(ptr != NULL) {
				*ptr = _T('\0');
				_tcscpy_s(pipeserv, array_length(pipeserv), ptr + 1);
			}
			arg_offset++;
#endif
#endif
		} else if(_strnicmp(argv[i], "-pj", 3) == 0) {
			enable_sjis2jis = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-p", 2) == 0) {
			if(IS_NUMERIC(argv[i][2])) {
				code_page = atoi(&argv[i][2]);
				set_code_page = true;
			} else {
				code_page = get_input_code_page();
			}
			arg_offset++;
#if defined(HAS_I286) || defined(HAS_I386)
		} else if(_strnicmp(argv[i], "-dpmi", 5) == 0) {
			if(argv[i][5] == '\0' || argv[i][5] == ':') {
				// -dpmi[:FILE[,OPTIONS]]
				load_dpmi_host = true;
				if(argv[i][5] == ':') {
					my_strcpy_s(dpmi_host_path, sizeof(dpmi_host_path), &argv[i][6]);
					char *comma = my_strchr(dpmi_host_path, ',');
					if(comma != NULL) {
						*comma = '\0';
						// "-dpmi:FILE," starts the host with no options
						my_snprintf(dpmi_host_opt, sizeof(dpmi_host_opt), " %s", comma + 1);
					}
				}
			}
			arg_offset++;
#endif
		} else if(_strnicmp(argv[i], "-d", 2) == 0) {
			no_windows = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-ep", 3) == 0) {
			msdos_path_only = 1;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-es", 3) == 0) {
			if(IS_NUMERIC(argv[i][3])) {
				env_size_option = ((atoi(&argv[i][3]) + 15) >> 4) << 4;
				env_size_option = max(160, min(32768, env_size_option));
			}
			arg_offset++;
		} else if(_strnicmp(argv[i], "-e", 2) == 0) {
			standard_env = 1;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-f", 2) == 0) {
			if(IS_NUMERIC(argv[i][2])) {
				max_files = min(max(atoi(&argv[i][2]), 20), MAX_FILES);
			}
			arg_offset++;
		} else if(_strnicmp(argv[i], "-i", 2) == 0) {
			ignore_illegal_insn = true;
			arg_offset++;
#if defined(HAS_I286) || defined(HAS_I386)
		} else if(_strnicmp(argv[i], "-ms", 3) == 0) {
			if(IS_NUMERIC(argv[i][3])) {
				UINT32 size = (UINT32)(atoi(&argv[i][3])) << 20;
				if(size >= MAX_MEM_MIN && size < MAX_MEM_LIMIT) {
					MAX_MEM = size;
				}
			}
			arg_offset++;
#endif
		} else if(_strnicmp(argv[i], "-m", 2) == 0) {
			limit_max_memory = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-n", 2) == 0) {
			int result = sscanf(argv[i] + 2, "%d,%d", &buf_height, &buf_width);
			if(result == 1) {
				buf_width = 0;
			} else if(result != 2) {
				buf_width = buf_height = 0;
			}
			if(buf_width <= 0 || buf_width > 0x7fff) {
				buf_width = 80;
			}
			if(buf_height <= 0 || buf_height > 0x7fff) {
				buf_height = 25;
			}
			switch_alt_buffer();
			arg_offset++;
		} else if(_strnicmp(argv[i], "-sd", 3) == 0) {
			sio_dsr_flow_ctrl = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-sc", 3) == 0) {
			sio_cts_flow_ctrl = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-s", 2) == 0) {
			if(IS_NUMERIC(argv[i][2])) {
				char *p0 = &argv[i][2], *p1, *p2, *p3;
				if((p1 = my_strchr(p0, ',')) != NULL && IS_NUMERIC(p1[1])) {
					sio_port_number[1] = atoi(p1 + 1);
					if((p2 = my_strchr(p1, ',')) != NULL && IS_NUMERIC(p2[1])) {
						sio_port_number[2] = atoi(p2 + 1);
						if((p3 = my_strchr(p2, ',')) != NULL && IS_NUMERIC(p3[1])) {
							sio_port_number[3] = atoi(p3 + 1);
						}
					}
				}
				sio_port_number[0] = atoi(p0);
			}
			if(sio_port_number[0] == 0 || sio_port_number[1] == 0 || sio_port_number[2] == 0 || sio_port_number[3] == 0) {
				get_sio_port_numbers();
			}
			arg_offset++;
		} else if(_strnicmp(argv[i], "-vt", 3) == 0) {
			use_vt = !use_vt;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-vm", 3) == 0) {
			video_card_type = VIDEO_CARD_MDA;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-vc", 3) == 0) {
			video_card_type = VIDEO_CARD_CGA;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-ve", 3) == 0) {
			// hidden option
			video_card_type = VIDEO_CARD_EGA;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-v", 2) == 0) {
			if(strlen(argv[i]) >= 5 && IS_NUMERIC(argv[i][2]) && argv[i][3] == '.' && IS_NUMERIC(argv[i][4]) && (argv[i][5] == '\0' || IS_NUMERIC(argv[i][5]))) {
				dos_major_version = true_major_version = argv[i][2] - '0';
				dos_minor_version = true_minor_version = (argv[i][4] - '0') * 10 + (argv[i][5] ? (argv[i][5] - '0') : 0);
				dos_version_specified = true;
			}
			arg_offset++;
		} else if(_strnicmp(argv[i], "-w", 2) == 0) {
			if(strlen(argv[i]) >= 5 && IS_NUMERIC(argv[i][2]) && argv[i][3] == '.' && IS_NUMERIC(argv[i][4]) && (argv[i][5] == '\0' || IS_NUMERIC(argv[i][5]))) {
				win_major_version = argv[i][2] - '0';
				win_minor_version = (argv[i][4] - '0') * 10 + (argv[i][5] ? (argv[i][5] - '0') : 0);
			}
			arg_offset++;
		} else if(_strnicmp(argv[i], "-x", 2) == 0) {
			UMB_TOP = EMS_TOP + EMS_SIZE;
			support_ems = true;
#ifdef SUPPORT_XMS
			support_xms = true;
#endif
			arg_offset++;
		} else if(_strnicmp(argv[i], "-a", 2) == 0) {
			ansi_sys = false;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-ld", 3) == 0) {
			my_strcpy_s(devices_to_load, sizeof(devices_to_load), &argv[i][3]);
			arg_offset++;
		} else if(_strnicmp(argv[i], "-l", 2) == 0) {
			box_line = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-g", 2) == 0) {
			glyph_char = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-h", 2) == 0) {
			hide_cursor = true;
			arg_offset++;
		} else if(_strnicmp(argv[i], "-t", 2) == 0) {
			if(argv[i][2] != '\0') {
				title = (char *)malloc(strlen(&argv[i][2]) + 1);
				strcpy(title, &argv[i][2]);
			}
			arg_offset++;
		} else {
			break;
		}
	}
#if defined(HAS_I286) || defined(HAS_I386)
	if(load_dpmi_host) {
		// the host is the DPMI provider, not Windows: programs that see
		// Windows call its VxDs (MS C 7 the VTD from int 2Fh AX=1684h)
		no_windows = true;
		// and it needs XMS or VCPI (as -x)
		UMB_TOP = EMS_TOP + EMS_SIZE;
		support_ems = true;
#ifdef SUPPORT_XMS
		support_xms = true;
#endif
	}
#endif
	if(argc < 2 + arg_offset) {
#ifdef _WIN64
	#ifdef HAS_IA32
		fprintf(stderr, "MS-DOS Player (ia32) for Win32-x64 console\n\n");
	#else
		fprintf(stderr, "MS-DOS Player (" CPU_MODEL_NAME(CPU_MODEL) ") for Win32-x64 console\n\n");
	#endif
#else
	#ifdef HAS_IA32
		fprintf(stderr, "MS-DOS Player (ia32) for Win32 console\n\n");
	#else
		fprintf(stderr, "MS-DOS Player (" CPU_MODEL_NAME(CPU_MODEL) ") for Win32 console\n\n");
	#endif
#endif
		fprintf(stderr,
			"Usage:\n\n"
			"MSDOS [-a] [-b] [-c[<fname>] [-p[<P>]]] [-d] [-e] [-ep] [-es<N>] [-f<N>] [-i]\n"
			"      [-m] [-ms<N>] [-pe|pd [-pj]] [-s[<P1>[,<P2>[,<P3>[,<P4>]]]] [-sc] [-sd]]\n"
			"      [-vm|vc] [-v<X.XX>] [-w<X.XX>] [-x] [-ld<driver>[;<driver>[;<driver>]]]\n"
			"      [-dpmi[:<host>[,<opts>]]] [-n<L>[,<C>]] [-l] [-h] [-vt] [-g] <command> [<options>]\n"
			"\n"
			"\t-a\tdisable ANSI.SYS\n"
			"\t-b\tstay busy during keyboard polling\n"
#ifdef _WIN64
			"\t-c\tconvert command file to 64bit execution file\n"
#else
			"\t-c\tconvert command file to 32bit execution file\n"
#endif
			"\t-p\trecord current code page when convert command file\n"
			"\t-d\tpretend running under straight DOS, not Windows\n"
			"\t-e\tuse a reduced environment block\n"
			"\t-ep\tthe PATH is MSDOS_PATH alone, when MSDOS_PATH is set\n"
			"\t-es\tuse the full environment in an N-byte block\n"
			"\t-f\tset the limit on number of files process can open\n"
			"\t-i\tignore invalid instructions\n"
			"\t-m\trestrict free memory to 0x7FFF paragraphs\n"
#if defined(HAS_I286) || defined(HAS_I386)
			"\t-ms\tset the memory size in MB (%d to %d, default %d)\n"
#endif
			"\t-pe\tenable ESC/P printer emulation\n"
			"\t-pd\toutput print data to host's LPT1 port directly\n"
			"\t-pj\tenable Shift JIS to JIS conversion of printer data forcely\n"
			"\t-s\tenable serial I/O and set host's COM port numbers\n"
			"\t-sc\tenable RTS/CTS flow control\n"
			"\t-sd\tenable DTR/DSR flow control\n"
			"\t-vm\tenable MDA only\n"
			"\t-vc\tenable CGA text mode only\n"
			"\t-v\tset the DOS version\n"
			"\t-w\tset the Windows version\n"
#if defined(SUPPORT_VCPI)
			"\t-x\tenable LIM EMS, VCPI, and XMS\n"
#elif defined(SUPPORT_XMS)
			"\t-x\tenable LIM EMS and XMS\n"
#else
			"\t-x\tenable LIM EMS\n"
#endif
			"\t-ld\tload device drivers\n"
#if defined(HAS_I286) || defined(HAS_I386)
			"\t-dpmi\tstart a DPMI host resident before the command\n"
#endif
			"\t-n\tcreate a new buffer (25 lines, 80 columns by default)\n"
			"\t-l\tdraw box lines with ank characters\n"
			"\t-vt\ttoggle vt mode, default is on for win10 and above\n"
			"\t-g\tuse cp437 glyphs for code points 0-31, always enabled in cp437\n"
			"\t-h\tallow making cursor invisible\n"
#if defined(HAS_I286) || defined(HAS_I386)
			, MAX_MEM_MIN >> 20, MAX_MEM_LIMIT >> 20, MAX_MEM_DEFAULT >> 20
#endif
		);
		
		if(!started_from_console) {
			fprintf(stderr, "\nStart this program from a command prompt!\n\nHit any key to quit...");
			while(!_kbhit()) {
				Sleep(10);
			}
		}
		if(!is_win2k_or_later) {
			SetErrorMode(old_error_mode);
		}
#ifdef _DEBUG
		_CrtDumpMemoryLeaks();
#endif
		return(EXIT_FAILURE);
	}
	if(convert_cmd_file) {
		retval = EXIT_FAILURE;
		if(name != NULL/* && _stricmp(name, "msdos.exe") == 0*/) {
			FILE *fp = NULL, *fs = NULL, *fo = NULL;
			int data;
			
			if(!(check_file_extension(argv[arg_offset + 1], ".COM") || check_file_extension(argv[arg_offset + 1], ".EXE"))) {
				fprintf(stderr, "Specify command file with extenstion (.COM or .EXE)\n");
			} else if((fp = my_fopen(full, "rb")) == NULL) {
				fprintf(stderr, "Can't open '%s'\n", name);
			} else {
				long offset = get_section_in_exec_file(fp, ".msdos");
				if(offset != 0) {
					UINT8 buffer[14];
					fseek(fp, offset, SEEK_SET);
					fread(buffer, sizeof(buffer), 1, fp);
					memset(path, 0, sizeof(path));
					fread(path, buffer[9], 1, fp);
					fprintf(stderr, "Command file '%s' was already embedded to '%s'\n", path, name);
				} else if((fs = my_fopen(argv[arg_offset + 1], "rb")) == NULL) {
					fprintf(stderr, "Can't open '%s'\n", argv[arg_offset + 1]);
				} else if((fo = my_fopen(new_exec_file, "wb")) == NULL) {
					fprintf(stderr, "Can't open '%s'\n", new_exec_file);
				} else {
					// read PE header of msdos.exe
					UINT8 header[0x400];
					fseek(fp, 0, SEEK_SET);
					fread(header, sizeof(header), 1, fp);
					
					_IMAGE_DOS_HEADER *dosHeader = (_IMAGE_DOS_HEADER *)(header + 0);
					DWORD dwTopOfSignature = dosHeader->e_lfanew;
					DWORD dwTopOfCoffHeader = dwTopOfSignature + 4;
					_IMAGE_FILE_HEADER *coffHeader = (_IMAGE_FILE_HEADER *)(header + dwTopOfCoffHeader);
					DWORD dwTopOfOptionalHeader = dwTopOfCoffHeader + sizeof(_IMAGE_FILE_HEADER);
					_IMAGE_OPTIONAL_HEADER *optionalHeader = (_IMAGE_OPTIONAL_HEADER *)(header + dwTopOfOptionalHeader);
					DWORD dwTopOfFirstSectionHeader = dwTopOfOptionalHeader + coffHeader->SizeOfOptionalHeader;
					
					_IMAGE_SECTION_HEADER *lastSectionHeader = (_IMAGE_SECTION_HEADER *)(header + dwTopOfFirstSectionHeader + IMAGE_SIZEOF_SECTION_HEADER * (coffHeader->NumberOfSections - 1));
					DWORD dwEndOfFile = lastSectionHeader->PointerToRawData + lastSectionHeader->SizeOfRawData;
					DWORD dwLastSectionSize = lastSectionHeader->SizeOfRawData;
					DWORD dwExtraLastSectionBytes = dwLastSectionSize % optionalHeader->SectionAlignment;
					if(dwExtraLastSectionBytes != 0) {
						DWORD dwRemain = optionalHeader->SectionAlignment - dwExtraLastSectionBytes;
						dwLastSectionSize += dwRemain;
					}
					DWORD dwVirtualAddress = lastSectionHeader->VirtualAddress + dwLastSectionSize;
					
					// store msdos.exe
					fseek(fp, 0, SEEK_SET);
					for(int i = 0; i < dwEndOfFile; i++) {
						if((data = fgetc(fp)) != EOF) {
							fputc(data, fo);
						} else {
							// we should not reach here :-(
							fputc(0, fo);
						}
					}
					
					// store options
					UINT8 flags = 0;
					UINT8 flags2 = 0;
					if(stay_busy) {
						flags |= 0x01;
					}
					if(no_windows) {
						flags |= 0x02;
					}
					if(standard_env) {
						flags |= 0x04;
					}
					if(ignore_illegal_insn) {
						flags |= 0x08;
					}
					if(limit_max_memory) {
						flags |= 0x10;
					}
					if(sio_port_number[0] != 0 || sio_port_number[1] != 0 || sio_port_number[2] != 0 || sio_port_number[3] != 0) {
						flags |= 0x20;
					}
					if(sio_dsr_flow_ctrl) {
						flags |= 0x40;
					}
					if(sio_cts_flow_ctrl) {
						flags |= 0x80;
					}
					if(support_ems) {
						flags2 |= 0x01;
					}
#ifdef SUPPORT_XMS
					if(support_xms) {
						flags2 |= 0x02;
					}
#endif
					if(ansi_sys) {
						flags2 |= 0x04;
					}
					if(box_line) {
						flags2 |= 0x08;
					}
					if(hide_cursor) {
						flags2 |= 0x10;
					}
#if defined(HAS_I286) || defined(HAS_I386)
					if(load_dpmi_host) {
						flags2 |= 0x20;
					}
#endif
					if(msdos_path_only) {
						flags2 |= 0x40;
					}
					fputc(flags, fo);
					fputc(flags2, fo);
					fputc((buf_width  >> 0) & 0xff, fo);
					fputc((buf_width  >> 8) & 0xff, fo);
					fputc((buf_height >> 0) & 0xff, fo);
					fputc((buf_height >> 8) & 0xff, fo);
					fputc(dos_major_version, fo);
					fputc(dos_minor_version, fo);
					fputc(win_major_version, fo);
					fputc(win_minor_version, fo);
					fputc((code_page >> 0) & 0xff, fo);
					fputc((code_page >> 8) & 0xff, fo);
					fputc(max_files, fo);
					fputc((video_card_type & 0x0f) | ((printer_type & 0x07) << 4) | (enable_sjis2jis ? 0x80 : 0), fo);
					fputc((MAX_MEM >> 20) & 0xff, fo);
					fputc((env_size_option >> 0) & 0xff, fo);
					fputc((env_size_option >> 8) & 0xff, fo);
					
					// store devices to load
					int devices_len = (int)strlen(devices_to_load);
					fputc((devices_len >> 0) & 0xff, fo);
					fputc((devices_len >> 8) & 0xff, fo);
					
#if defined(HAS_I286) || defined(HAS_I386)
					// store dpmi host
					int dpmi_host_path_len = (int)strlen(dpmi_host_path);
					int dpmi_host_opt_len  = (int)strlen(dpmi_host_opt);
#else
					int dpmi_host_path_len = 0;
					int dpmi_host_opt_len  = 0;
#endif
					fputc((dpmi_host_path_len >> 0) & 0xff, fo);
					fputc((dpmi_host_path_len >> 8) & 0xff, fo);
					fputc((dpmi_host_opt_len  >> 0) & 0xff, fo);
					fputc((dpmi_host_opt_len  >> 8) & 0xff, fo);
					
					// store title
					int title_len = title ? (int)strlen(title) : 0;
					fputc(title_len, fo);
					// store command file info
					MyGetFullPathNameA(argv[arg_offset + 1], MAX_PATH, full, &name);
					int name_len = (int)strlen(name);
					fseek(fs, 0, SEEK_END);
					long file_size = ftell(fs);
					
					fputc(name_len, fo);
					fputc((file_size >>  0) & 0xff, fo);
					fputc((file_size >>  8) & 0xff, fo);
					fputc((file_size >> 16) & 0xff, fo);
					fputc((file_size >> 24) & 0xff, fo);
					
					if(devices_len) {
						fwrite(devices_to_load, devices_len, 1, fo);
					}
#if defined(HAS_I286) || defined(HAS_I386)
					if(dpmi_host_path_len) {
						fwrite(dpmi_host_path, dpmi_host_path_len, 1, fo);
					}
					if(dpmi_host_opt_len) {
						fwrite(dpmi_host_opt,  dpmi_host_opt_len,  1, fo);
					}
#endif
					if(title_len) {
						fwrite(title, title_len, 1, fo);
					}
					fwrite(name, name_len, 1, fo);
					
					// store command file
					fseek(fs, 0, SEEK_SET);
					for(int i = 0; i < file_size; i++) {
						if((data = fgetc(fs)) != EOF) {
							fputc(data, fo);
						} else {
							// we should not reach here :-(
							fputc(0, fo);
						}
					}
					
					// store padding data and update pe header
					_IMAGE_SECTION_HEADER *newSectionHeader = (_IMAGE_SECTION_HEADER *)(header + dwTopOfFirstSectionHeader + IMAGE_SIZEOF_SECTION_HEADER * coffHeader->NumberOfSections);
					coffHeader->NumberOfSections++;
					memset(newSectionHeader, 0, IMAGE_SIZEOF_SECTION_HEADER);
					memcpy(newSectionHeader->Name, ".msdos", 6);
					newSectionHeader->VirtualAddress = dwVirtualAddress;
					newSectionHeader->PointerToRawData = dwEndOfFile;
					newSectionHeader->Characteristics = IMAGE_SCN_CNT_INITIALIZED_DATA | IMAGE_SCN_MEM_DISCARDABLE;
					newSectionHeader->SizeOfRawData = 14 + name_len + file_size;
					DWORD dwExtraRawBytes = newSectionHeader->SizeOfRawData % optionalHeader->FileAlignment;
					if(dwExtraRawBytes != 0) {
						static const char padding[] = "PADDINGXXPADDING";
						DWORD dwRemain = optionalHeader->FileAlignment - dwExtraRawBytes;
						for(int i = 0; i < dwRemain; i++) {
							if(i < 2) {
								fputc(padding[i & 15], fo);
							} else {
								fputc(padding[(i - 2) & 15], fo);
							}
						}
						newSectionHeader->SizeOfRawData += dwRemain;
					}
					newSectionHeader->Misc.VirtualSize = newSectionHeader->SizeOfRawData;
					
					DWORD dwNewSectionSize = newSectionHeader->SizeOfRawData;
					DWORD dwExtraNewSectionBytes = dwNewSectionSize % optionalHeader->SectionAlignment;
					if(dwExtraNewSectionBytes != 0) {
						DWORD dwRemain = optionalHeader->SectionAlignment - dwExtraNewSectionBytes;
						dwNewSectionSize += dwRemain;
					}
					optionalHeader->SizeOfImage += dwNewSectionSize;
					
					fseek(fo, 0, SEEK_SET);
					fwrite(header, sizeof(header), 1, fo);
					
					fprintf(stderr, "'%s' is successfully created\n", new_exec_file);
					retval = EXIT_SUCCESS;
				}
			}
			if(fp != NULL) {
				fclose(fp);
			}
			if(fs != NULL) {
				fclose(fs);
			}
			if(fo != NULL) {
				fclose(fo);
			}
		}
		if(!is_win2k_or_later) {
			SetErrorMode(old_error_mode);
		}
#ifdef _DEBUG
		_CrtDumpMemoryLeaks();
#endif
		return(retval);
	}
	
	hConOut = CreateFileA("CONOUT$", GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	hConIn = CreateFileA("CONIN$", GENERIC_READ | GENERIC_WRITE,
		FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, 0, NULL);
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	CONSOLE_CURSOR_INFO ci;
	CONSOLE_FONT_INFOEX fi;
	wchar_t wcWindowTitle[1024];
	
	if(!GetConsoleTitleW(wcWindowTitle, 1024)) {
		wcWindowTitle[0] = L'\0';
	}
	GetConsoleMode(hConIn, &dwConsoleMode);
	SetFileApisToOEM();

	if(use_vt) {
		DWORD mode;
		if(GetConsoleMode(hConOut, &mode)) {
			SetConsoleMode(hConOut, mode | ENABLE_PROCESSED_OUTPUT | ENABLE_VIRTUAL_TERMINAL_PROCESSING);
			dwConsoleMode &= ~ENABLE_LINE_INPUT;
			SetConsoleMode(hConIn, dwConsoleMode);
		} else {
			use_vt = false;
		}
	}
	
	if(is_win2k_or_later) {
		SetPriorityClass(GetCurrentProcess(), ABOVE_NORMAL_PRIORITY_CLASS);
	}
	if(use_service_thread) {
		InitializeCriticalSection(&input_crit_sect);
		InitializeCriticalSection(&key_buf_crit_sect);
		InitializeCriticalSection(&putch_crit_sect);
		main_thread_id = GetCurrentThreadId();
	}
	
	if(set_code_page) {
		set_input_code_page(code_page);
		set_output_code_page(code_page);
	}
	get_console_buffer_success = (MyGetConsoleScreenBufferInfo(hConOut, &csbi) != 0);
	get_console_cursor_success = use_vt ? false : (GetConsoleCursorInfo(hConOut, &ci) != 0);
	get_console_font_success = get_console_font_info(&fi);
	
	if(!get_console_cursor_success) {
		ci.bVisible = TRUE;
	}
	ci_old = ci_new = ci;
	fi_new = fi;
	font_width  = fi.dwFontSize.X;
	font_height = fi.dwFontSize.Y;
	
	for(int y = 0; y < SCR_BUF_WIDTH; y++) {
		for(int x = 0; x < SCR_BUF_HEIGHT; x++) {
			SCR_BUF(y,x).Char.AsciiChar = ' ';
			SCR_BUF(y,x).Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
		}
	}
	if(get_console_buffer_success) {
		scr_width = csbi.dwSize.X;
		scr_height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
		
		// v-text shadow buffer size must be lesser than 0x7fd0
		if((scr_width > SCR_BUF_WIDTH) || (scr_height > SCR_BUF_HEIGHT) || (scr_width * scr_height * 2 > 0x7fd0) ||
		   (buf_width != 0 && buf_width != scr_width) || (buf_height != 0 && buf_height != scr_height)) {
			scr_width = min(buf_width != 0 ? buf_width : scr_width, SCR_BUF_WIDTH);
			scr_height = min(buf_height != 0 ? buf_height : scr_height, SCR_BUF_HEIGHT);
			if(scr_width * scr_height * 2 > 0x7fd0) {
				scr_width = 80;
				scr_height = 25;
			}
			screen_size_changed = true;
		}
	} else {
		// for a proof (not a console)
		scr_width = 80;
		scr_height = 25;
	}
	scr_buf_size.X = scr_width;
	scr_buf_size.Y = scr_height;
	scr_buf_pos.X = scr_buf_pos.Y = 0;
	scr_top = csbi.srWindow.Top;
	cursor_moved = false;
	cursor_moved_by_crtc = false;
	
	kbc_buffer = new FIFO(4096);
	
	hardware_init();
	
#ifdef USE_DEBUGGER
	debugger_init();
#endif
	if(env_size_option == 0) {
		env_size = standard_env ? 2048 : 8192;
		int argv_top = arg_offset + 1;
		int argc_tmp = argc - argv_top;
		if(argc_tmp > 1 && (_stricmp(msdos_file_name(argv[argv_top]), "COMMAND.COM") == 0 || _stricmp(msdos_file_name(argv[argv_top]), "COMMAND") == 0)) {
			for(int i = argv_top + 1; i < argc; i++) {
				if(_strnicmp(argv[i], "/E:", 3) == 0) {
					env_size = ((atoi(&argv[i][3]) + 15) >> 4) << 4;
				}
			}
		}
	} else {
		env_size = env_size_option;
	}
	env_size = max(160, min(32768, env_size));
	
	if(msdos_init(argc - (arg_offset + 1), argv + (arg_offset + 1), envp, standard_env, msdos_path_only)) {
		retval = EXIT_FAILURE;
	} else {
#if defined(_MSC_VER) && (_MSC_VER >= 1400)
		_set_invalid_parameter_handler((_invalid_parameter_handler)ignore_invalid_parameters);
#endif
		SetConsoleCtrlHandler(ctrl_handler, TRUE);
		
		if(screen_size_changed) {
			change_console_size(scr_width, scr_height);
		}
		TIMECAPS caps;
		timeGetDevCaps(&caps, sizeof(TIMECAPS));
		timeBeginPeriod(caps.wPeriodMin);
		if(use_vram_thread) {
			InitializeCriticalSection(&vram_crit_sect);
			HANDLE hThread = CreateThread(NULL, 4096, vram_thread, NULL, 0, NULL);
			if(hThread != NULL) {
				CloseHandle(hThread);
			}
		}
#ifdef USE_DEBUGGER
		HANDLE hThread = CreateThread(NULL, 0, debugger_thread, NULL, 0, NULL);
		if(hThread != NULL) {
			CloseHandle(hThread);
		}
		// wait until telnet client starts and connects to me
		if(_access(debugger_get_ttermpro_path(), 0) == 0 ||
		   _access(debugger_get_ttermpro_x86_path(), 0) == 0 ||
		   _access(debugger_get_putty_path(), 0) == 0 ||
		   _access(debugger_get_putty_x86_path(), 0) == 0 ||
		   _access(debugger_get_telnet_path(), 0) == 0 ||
		   _access(debugger_get_telnet_x86_path(), 0) == 0) {
			for(int i = 0; i < 100 && cli_socket == 0; i++) {
				Sleep(100);
			}
		}
#endif
		hardware_run();
		
		if(use_vram_thread) {
			vram_flush();
			DeleteCriticalSection(&vram_crit_sect);
		}
		timeEndPeriod(caps.wPeriodMin);
		
		// restore console settings
		if(restore_multibyte_cp) {
			set_multibyte_code_page(multibyte_cp);
		}
		if(restore_input_cp) {
			set_input_code_page(input_cp);
		}
		if(restore_output_cp) {
			set_output_code_page(output_cp);
		}
		if(get_console_buffer_success) {
			if(restore_console_size && !use_vt) {
				// window can't be bigger than buffer,
				// buffer can't be smaller than window,
				// so make a tiny window,
				// set the required buffer,
				// then set the required window
				CONSOLE_SCREEN_BUFFER_INFO cur_csbi;
				SMALL_RECT rect;
				GetConsoleScreenBufferInfo(hConOut, &cur_csbi);
				int min_width  = min(cur_csbi.srWindow.Right - cur_csbi.srWindow.Left + 1, csbi.srWindow.Right - csbi.srWindow.Left + 1);
				int min_height = min(cur_csbi.srWindow.Bottom - cur_csbi.srWindow.Top + 1, csbi.srWindow.Bottom - csbi.srWindow.Top + 1);
				
				SET_RECT(rect, 0, cur_csbi.srWindow.Top, min_width - 1, cur_csbi.srWindow.Top + min_height - 1);
				SetConsoleWindowInfo(hConOut, TRUE, &rect);
				SetConsoleScreenBufferSize(hConOut, csbi.dwSize);
				SET_RECT(rect, 0, 0, csbi.srWindow.Right - csbi.srWindow.Left, csbi.srWindow.Bottom - csbi.srWindow.Top);
				if(!SetConsoleWindowInfo(hConOut, TRUE, &rect)) {
					SetWindowPos(get_console_window_handle(), NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
					SetConsoleWindowInfo(hConOut, TRUE, &rect);
				}
			}
		}
		if(get_console_font_success) {
			if(restore_console_font) {
				set_console_font_info(&fi);
			}
		}
		if(get_console_buffer_success) {
			if(restore_console_size && !use_vt) {
				SMALL_RECT rect;
				SetConsoleScreenBufferSize(hConOut, csbi.dwSize);
				SET_RECT(rect, 0, 0, csbi.srWindow.Right - csbi.srWindow.Left, csbi.srWindow.Bottom - csbi.srWindow.Top);
				if(!SetConsoleWindowInfo(hConOut, TRUE, &rect)) {
					SetWindowPos(get_console_window_handle(), NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
					SetConsoleWindowInfo(hConOut, TRUE, &rect);
				}
			}
			MySetConsoleTextAttribute(hConOut, csbi.wAttributes);
		}
		if(get_console_cursor_success) {
			if(restore_console_cursor) {
				SetConsoleCursorInfo(hConOut, &ci);
			}
		}
		if(use_vt) {
			WriteConsoleA(hConOut, "\x1b[!p\x1b[0 q", 9, NULL, NULL);
		}
		if(is_win2k_or_later && (dwConsoleMode & (ENABLE_INSERT_MODE | ENABLE_QUICK_EDIT_MODE))) {
			SetConsoleMode(hConIn, dwConsoleMode | ENABLE_EXTENDED_FLAGS);
		} else {
			SetConsoleMode(hConIn, dwConsoleMode);
		}
		
		msdos_finish();
		
		SetConsoleCtrlHandler(ctrl_handler, FALSE);
	}
	if(temp_file_created) {
		MyDeleteFileA(temp_file_path);
		temp_file_created = false;
	}
	hardware_finish();
	
	if(kbc_buffer != NULL) {
		delete kbc_buffer;
		kbc_buffer = NULL;
	}
	if(use_service_thread) {
		DeleteCriticalSection(&input_crit_sect);
		DeleteCriticalSection(&key_buf_crit_sect);
		DeleteCriticalSection(&putch_crit_sect);
	}
	CloseHandle(hConOut);
	CloseHandle(hConIn);
	if(!is_win2k_or_later) {
		SetErrorMode(old_error_mode);
	}
	if(wcWindowTitle[0]) {
		SetConsoleTitleW(wcWindowTitle);
	}
#ifdef _DEBUG
	_CrtDumpMemoryLeaks();
#endif
	return(retval);
}

/* ----------------------------------------------------------------------------
	console
---------------------------------------------------------------------------- */

void change_console_size(int width, int height)
{
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	SMALL_RECT rect;
	COORD co;
	
	if(!use_vt) {  // window cannot be resized in vt mode
		if(is_win10_or_later && active_code_page == 932) {
			if(wcscmp(fi_new.FaceName, L"Terminal") != 0) {
				set_console_font_size(font_width, font_height);
			}
		}
	
		GetConsoleScreenBufferInfo(hConOut, &csbi);
	
		int cur_window_width  = csbi.srWindow.Right - csbi.srWindow.Left + 1;
		int cur_window_height = csbi.srWindow.Bottom - csbi.srWindow.Top + 1;
		int cur_buffer_width  = csbi.dwSize.X;
		int cur_buffer_height = csbi.dwSize.Y;
		
		// workaround win10 conhost v2 bug that crash when cursor is out of range
		if(is_win10_or_later) {
			co.X = 0;
			co.Y = 0;
			MySetConsoleCursorPosition(hConOut, co);
		}
		
		if(csbi.srWindow.Top != 0 || csbi.dwCursorPosition.Y > height - 1) {
			if(cur_window_width == width && cur_window_height == height) {
				ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &csbi.srWindow);
				SET_RECT(rect, 0, 0, width - 1, height - 1);
				WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
			} else if(csbi.dwCursorPosition.Y > height - 1) {
				SET_RECT(rect, 0, csbi.dwCursorPosition.Y - (height - 1), width - 1, csbi.dwCursorPosition.Y);
				ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
				SET_RECT(rect, 0, 0, width - 1, height - 1);
				WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
			}
		}
		if(!is_win10_or_later && (csbi.dwCursorPosition.X > width - 1 || csbi.dwCursorPosition.Y > height - 1)) {
			co.X = min(width - 1, csbi.dwCursorPosition.X - csbi.srWindow.Left);
			co.Y = min(height - 1, csbi.dwCursorPosition.Y - csbi.srWindow.Top);
			SetConsoleCursorPosition(hConOut, co);
			cursor_moved = true;
			cursor_moved_by_crtc = false;
		}
		
		// window can't be bigger than buffer,
		// buffer can't be smaller than window,
		// so make a tiny window,
		// set the required buffer,
		// then set the required window
		int min_width  = min(cur_window_width,  width );
		int min_height = min(cur_window_height, height);
		
		if(cur_window_width != min_width || cur_window_height != min_height) {
			SET_RECT(rect, 0, csbi.srWindow.Top, min_width - 1, csbi.srWindow.Top + min_height - 1);
			if(!SetConsoleWindowInfo(hConOut, TRUE, &rect)) {
				SetWindowPos(get_console_window_handle(), NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
				SetConsoleWindowInfo(hConOut, TRUE, &rect);
			}
			cur_window_width  = min_width;
			cur_window_height = min_height;
		}
		if(cur_buffer_width != width || cur_buffer_height != height) {
			co.X = width;
			co.Y = height;
			SetConsoleScreenBufferSize(hConOut, co);
		}
		if(cur_window_width != width || cur_window_height != height) {
			SET_RECT(rect, 0, 0, width - 1, height - 1);
			if(!SetConsoleWindowInfo(hConOut, TRUE, &rect)) {
				SetWindowPos(get_console_window_handle(), NULL, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
				SetConsoleWindowInfo(hConOut, TRUE, &rect);
			}
		}
		
		// restore cursor position
		if(is_win10_or_later) {
			co.X = min(width - 1, csbi.dwCursorPosition.X - csbi.srWindow.Left);
			co.Y = min(height - 1, csbi.dwCursorPosition.Y - csbi.srWindow.Top);
			SetConsoleCursorPosition(hConOut, co);
			cursor_moved = true;
			cursor_moved_by_crtc = false;
		}
		restore_console_size = true;
	}
	
	scr_width = scr_buf_size.X = width;
	scr_height = scr_buf_size.Y = height;
	scr_top = 0;
	
	clear_scr_buffer(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
	
	int regen = min(scr_width * scr_height * 2, 0x8000);
	text_vram_end_address = text_vram_top_address + regen;
	shadow_buffer_end_address = shadow_buffer_top_address + regen;
	
	if(regen > 0x4000) {
		regen = 0x8000;
		vram_pages = 1;
	} else if(regen > 0x2000) {
		regen = 0x4000;
		vram_pages = 2;
	} else if(regen > 0x1000) {
		regen = 0x2000;
		vram_pages = 4;
	} else {
		regen = 0x1000;
		vram_pages = 8;
	}
	*(UINT16 *)(mem + 0x44a) = scr_width;
	*(UINT16 *)(mem + 0x44c) = regen;
	*(UINT8  *)(mem + 0x484) = scr_height - 1;
	
	mouse.min_position.x = 0;
	mouse.min_position.y = 0;
	mouse.max_position.x = 8 * (scr_width  - 1);
	mouse.max_position.y = 8 * (scr_height - 1);
}

void clear_scr_buffer(WORD attr)
{
	for(int y = 0; y < scr_height; y++) {
		for(int x = 0; x < scr_width; x++) {
			SCR_BUF(y,x).Char.AsciiChar = ' ';
			SCR_BUF(y,x).Attributes = attr;
		}
	}
}

bool update_console_input()
{
	enter_input_lock();
	
	DWORD dwNumberOfEvents = 0;
	DWORD dwRead;
	INPUT_RECORD ir[16];
	CONSOLE_SCREEN_BUFFER_INFO csbi = {0};
	bool result = false;
	
	if(GetNumberOfConsoleInputEvents(hConIn, &dwNumberOfEvents) && dwNumberOfEvents) {
		if(ReadConsoleInputA(hConIn, ir, 16, &dwRead)) {
			for(int i = 0; i < dwRead; i++) {
				if(ir[i].EventType & MOUSE_EVENT) {
					if(ir[i].Event.MouseEvent.dwEventFlags & MOUSE_MOVED) {
						if(mouse.hidden == 0 || mouse.enabled_ps2) {
							// NOTE: if restore_console_size, console is not scrolled
							if(!restore_console_size && csbi.srWindow.Bottom == 0 && !use_vt) {
								GetConsoleScreenBufferInfo(hConOut, &csbi);
							}
							// FIXME: character size is always 8x8 ???
							int x = 8 * (ir[i].Event.MouseEvent.dwMousePosition.X);
							int y = 8 * (ir[i].Event.MouseEvent.dwMousePosition.Y - csbi.srWindow.Top);
							
							if(mouse.position.x != x || mouse.position.y != y) {
								mouse.position.x = x;
								mouse.position.y = y;
								mouse.status |= 1;
								mouse.status_alt |= 1;
							}
						}
					}
					for(int j = 0; j < MAX_MOUSE_BUTTONS; j++) {
						static const DWORD bits[] = {
							FROM_LEFT_1ST_BUTTON_PRESSED,	// left
							RIGHTMOST_BUTTON_PRESSED,	// right
							FROM_LEFT_2ND_BUTTON_PRESSED,	// middle
						};
						bool prev_status = mouse.buttons[j].status;
						mouse.buttons[j].status = ((ir[i].Event.MouseEvent.dwButtonState & bits[j]) != 0);
						
						if(!prev_status && mouse.buttons[j].status) {
							mouse.buttons[j].pressed_times++;
							mouse.buttons[j].pressed_position.x = mouse.position.x;
							mouse.buttons[j].pressed_position.y = mouse.position.y;
							if(j < 2) {
								mouse.status_alt |= 2 << (j * 2);
							}
							mouse.status |= 2 << (j * 2);
						} else if(prev_status && !mouse.buttons[j].status) {
							mouse.buttons[j].released_times++;
							mouse.buttons[j].released_position.x = mouse.position.x;
							mouse.buttons[j].released_position.y = mouse.position.y;
							if(j < 2) {
								mouse.status_alt |= 4 << (j * 2);
							}
							mouse.status |= 4 << (j * 2);
						}
					}
					if(ir[i].Event.MouseEvent.dwEventFlags & MOUSE_WHEELED) {
						INT16 wheeldir = (INT16)(ir[i].Event.MouseEvent.dwButtonState >> 16);
						ir[i].EventType = KEY_EVENT;
						ir[i].Event.KeyEvent.bKeyDown = TRUE;
						ir[i].Event.KeyEvent.wRepeatCount = 1;
						ir[i].Event.KeyEvent.dwControlKeyState = 0x80000000 | ENHANCED_KEY;
						ir[i].Event.KeyEvent.uChar.AsciiChar = 0;
						if(wheeldir > 0) {
							ir[i].Event.KeyEvent.wVirtualKeyCode = VK_UP;
							ir[i].Event.KeyEvent.wVirtualScanCode = 0x48;
						} else {
							ir[i].Event.KeyEvent.wVirtualKeyCode = VK_DOWN;
							ir[i].Event.KeyEvent.wVirtualScanCode = 0x50;
						}
					}
				}
				if(ir[i].EventType & KEY_EVENT) {
#ifdef ENABLE_DEBUG_IOPORT
					if(fp_debug_log != NULL) {
						fprintf(fp_debug_log, "key %s %x %x\n", ir[i].Event.KeyEvent.bKeyDown ? "down" : "up", ir[i].Event.KeyEvent.wVirtualScanCode, ir[i].Event.KeyEvent.uChar.AsciiChar);
					}
#endif
					// update keyboard flags in BIOS data area
					if(ir[i].Event.KeyEvent.wVirtualKeyCode == VK_INSERT && ir[i].Event.KeyEvent.bKeyDown) {
						if(!(mem[0x417] & 0x80)) {
							mem[0x417] |= 0x80;
						} else {
							mem[0x417] &= ~0x80;
						}
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & CAPSLOCK_ON) {
						mem[0x417] |= 0x40;
					} else {
						mem[0x417] &= ~0x40;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & NUMLOCK_ON) {
						mem[0x417] |= 0x20;
					} else {
						mem[0x417] &= ~0x20;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & SCROLLLOCK_ON) {
						mem[0x417] |= 0x10;
					} else {
						mem[0x417] &= ~0x10;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) {
						if(mouse.buttons[0].status || mouse.buttons[1].status) {
							mouse.status_alt |= 0x80;
						}
						mem[0x417] |= 0x08;
					} else {
						mem[0x417] &= ~0x08;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) {
						if(mouse.buttons[0].status || mouse.buttons[1].status) {
							mouse.status_alt |= 0x40;
						}
						mem[0x417] |= 0x04;
					} else {
						mem[0x417] &= ~0x04;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & SHIFT_PRESSED) {
						if(mouse.buttons[0].status || mouse.buttons[1].status) {
							mouse.status_alt |= 0x20;
						}
						if(!(mem[0x417] & 0x03)) {
							mem[0x417] |= 0x02; // left shift
						}
					} else {
						mem[0x417] &= ~0x03;
					}
					// these might get stuck if they are pressed when focus is lost
					if(ir[i].Event.KeyEvent.wVirtualKeyCode == VK_INSERT) {
						if(ir[i].Event.KeyEvent.bKeyDown) {
							mem[0x418] |= 0x80;
						} else {
							mem[0x418] &= ~0x80;
						}
					}
					if(ir[i].Event.KeyEvent.wVirtualKeyCode == VK_CAPITAL) {
						if(ir[i].Event.KeyEvent.bKeyDown) {
							mem[0x418] |= 0x40;
						} else {
							mem[0x418] &= ~0x40;
						}
					}
					if(ir[i].Event.KeyEvent.wVirtualKeyCode == VK_NUMLOCK) {
						if(ir[i].Event.KeyEvent.bKeyDown) {
							mem[0x418] |= 0x20;
						} else {
							mem[0x418] &= ~0x20;
						}
					}
					if(ir[i].Event.KeyEvent.wVirtualKeyCode == VK_SCROLL) {
						if(ir[i].Event.KeyEvent.bKeyDown) {
							mem[0x418] |= 0x10;
						} else {
							mem[0x418] &= ~0x10;
						}
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & LEFT_ALT_PRESSED) {
						mem[0x418] |= 0x02;
					} else {
						mem[0x418] &= ~0x02;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & LEFT_CTRL_PRESSED) {
						mem[0x418] |= 0x01;
					} else {
						mem[0x418] &= ~0x01;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & RIGHT_ALT_PRESSED) {
						mem[0x496] |= 0x08;
					} else {
						mem[0x496] &= ~0x08;
					}
					if(ir[i].Event.KeyEvent.dwControlKeyState & RIGHT_CTRL_PRESSED) {
						mem[0x496] |= 0x04;
					} else {
						mem[0x496] &= ~0x04;
					}
					// update dos key buffer
					UINT8 chr = ir[i].Event.KeyEvent.uChar.AsciiChar;
					UINT8 scn = ir[i].Event.KeyEvent.wVirtualScanCode & 0xff;
					UINT8 enh = ir[i].Event.KeyEvent.dwControlKeyState & ENHANCED_KEY ? 0xe0 : 0x00;
					UINT8 scn_old = scn;
					
					if(ir[i].Event.KeyEvent.bKeyDown) {
						// make
						if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) {
							if(scn == 0x0e) {
								chr = 0x00; // Alt + Back
							} else if(scn == 0x35 && (ir[i].Event.KeyEvent.dwControlKeyState & ENHANCED_KEY)) {
								chr = 0x00; // Alt + [K] /
							}
						} else if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED | SHIFT_PRESSED)) {
							if(scn == 0x0f) {
								chr = 0x00; // Shift/Ctrl + Tab
							}
						}
						if(chr == 0x00) {
							if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) {
								if(scn == 0x35) {
									scn = 0xa4;		// Keypad /
								} else if(scn >= 0x3b && scn <= 0x44) {
									scn += 0x68 - 0x3b;	// F1 to F10
								} else if(scn == 0x57 || scn == 0x58) {
									scn += 0x8b - 0x57;	// F11 & F12
								} else if(scn >= 0x47 && scn <= 0x53) {
									scn += 0x97 - 0x47;	// Edit/Arrow clusters
								}
							} else if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) {
								if(scn == 0x03) {
									// Ctrl + 2 -> (0x00, 0x03)
								} else if(scn == 0x07) {
									chr = 0x1e;	// Ctrl + ^
								} else if(scn == 0x0c) {
									chr = 0x1f;	// Ctrl + _
								} else if(scn == 0x0f) {
									scn = 0x94;	// Ctrl + Tab
								} else if(scn == 0x37 && (ir[i].Event.KeyEvent.dwControlKeyState & ENHANCED_KEY)) {
									scn = 0x72;	// Ctrl + PrtSc
								} else if(scn >= 0x35 && scn <= 0x58) {
									static const UINT8 ctrl_map[] = {
										0x95,	// Keypad /
										0,
										0x96,	// Keypad *
										0, 0, 0,
										0x5e,	// F1
										0x5f,	// F2
										0x60,	// F3
										0x61,	// F4
										0x62,	// F5
										0x63,	// F6
										0x64,	// F7
										0x65,	// F8
										0x66,	// F9
										0x67,	// F10
										0,
										0,
										0x77,	// Home
										0x8d,	// Up
										0x84,	// PgUp
										0x8e,	// Keypad -
										0x73,	// Left
										0x8f,	// Keypad Center
										0x74,	// Right
										0x90,	// Keypad +
										0x75,	// End
										0x91,	// Down
										0x76,	// PgDn
										0x92,	// Insert
										0x93,	// Delete
										0, 0, 0,
										0x89,	// F11
										0x8a,	// F12
									};
									scn = ctrl_map[scn - 0x35];
								} else {
									scn = 0x00; // undefined, should be ignored
								}
							} else if(ir[i].Event.KeyEvent.dwControlKeyState & SHIFT_PRESSED) {
								if(scn >= 0x3b && scn <= 0x44) {
									scn += 0x54 - 0x3b;	// F1 to F10
								} else if(scn == 0x57 || scn == 0x58) {
									scn += 0x87 - 0x57;	// F11 & F12
								}
							} else if(scn == 0x57 || scn == 0x58) {
								scn += 0x85 - 0x57;
							}
							// ignore Shift, Ctrl, Alt, Win and Menu keys
							if(scn != 0x00 && scn != 0x1d && scn != 0x2a && scn != 0x36 && scn != 0x38 && !(scn >= 0x5b && scn <= 0x5d && scn == scn_old)) {
								if(kbc_buffer != NULL) {
									enter_key_buf_lock();
									if(enh) {
										if(!(scn >= 0x78 && scn != 0x84)) {
											set_kbc_buffer(0x00, enh, enh);
											chr = enh;
										}
									}
									set_kbc_buffer(chr, scn, scn & 0x7f);
									leave_key_buf_lock();
								}
							}
						} else {
							if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) {
								if(scn >= 0x02 && scn <= 0x0d) {
									scn += 0x78 - 0x02;	// 1 to 0 - =
								}
								chr = 0x00;
							} else if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED)) {
								if(scn == 0x0e) {
									chr = 0x7f;	// Ctrl + Back
								} else if(scn == 0x1c) {
									chr = 0x0a;	// Ctrl + Enter
								}
							}
							if(ir[i].Event.KeyEvent.dwControlKeyState & ENHANCED_KEY) {
								if(scn == 0x1c) {
									if(ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_ALT_PRESSED | RIGHT_ALT_PRESSED)) {
										scn = 0xa6;	// Alt + Keypad Enter
									} else {
										scn = 0xe0;	// Keypad Enter
									}
								} else if(scn == 0x35) {
									scn = 0xe0;	// Keypad /
								}
							}
							if(kbc_buffer != NULL) {
								enter_key_buf_lock();
								if(enh) {
									set_kbc_buffer(0x00, enh, enh);
									chr = enh;
								}
								set_kbc_buffer(chr, scn, scn & 0x7f);
								leave_key_buf_lock();
							}
						}
					} else {
						// break
						if(chr == 0x03 && (ir[i].Event.KeyEvent.dwControlKeyState & (LEFT_CTRL_PRESSED | RIGHT_CTRL_PRESSED))) {
							// Ctrl + Break, Ctrl + C
							// NOTE: C/Break pressing event was captured by cnosole host and is missing
							if(scn == 0x46) {
								if(kbc_buffer != NULL) {
									enter_key_buf_lock();
									set_kbc_buffer(0x00, 0x00, scn & 0x7f); // set Break pressed to bey buffer
									set_kbc_buffer(0x00, 0x00, scn | 0x80);
									leave_key_buf_lock();
								}
//								ctrl_break_pressed = true;
								mem[0x471] = 0x80;
								raise_int_1bh = true;
							} else if(scn == 0x2e) {
								if(kbc_buffer != NULL) {
									enter_key_buf_lock();
									set_kbc_buffer(chr, scn, scn & 0x7f); // set C pressed to key buffer
									set_kbc_buffer(chr, scn, scn | 0x80);
									leave_key_buf_lock();
								}
//								ctrl_c_pressed = true;
							} else {
								if(kbc_buffer != NULL) {
									enter_key_buf_lock();
									set_kbc_buffer(chr, scn, scn | 0x80);
									leave_key_buf_lock();
								}
							}
						} else {
							// ignore Shift, Ctrl, Alt, Win and Menu keys also when released
							if(scn != 0x1d && scn != 0x2a && scn != 0x36 && scn != 0x38 && !(scn >= 0x5b && scn <= 0x5d)) {
								if(kbc_buffer != NULL) {
									enter_key_buf_lock();
									if(enh) {
										set_kbc_buffer(0x00, enh, enh);
										chr = enh;
									}
									set_kbc_buffer(chr, scn, scn | 0x80);
									leave_key_buf_lock();
								}
							}
						}
					}
					result = key_changed = true;
					// IME may be on and it may causes screen scroll up and cursor position change
					cursor_moved = true;
					
					if((ir[i].Event.KeyEvent.dwControlKeyState >> 16) == 0x8000) {
						ir[i].Event.KeyEvent.bKeyDown = FALSE;
						ir[i].Event.KeyEvent.dwControlKeyState = 0;
						i--;
					}
				}
			}
		}
	}
	leave_input_lock();
	return(result);
}

bool update_key_buffer()
{
	// this function makes key buffer not empty just now, without waiting IRQ 1 raised
	bool buf_empty = true;
	bool kbc_empty = true;
	
	if(pcbios_is_key_buffer_empty()) {
		if(kbc_buffer != NULL) {
			enter_key_buf_lock();
			kbc_empty  = kbc_buffer->empty();
			leave_key_buf_lock();
			
			if(kbc_empty) {
				if(update_console_input()) {
					kbc_empty = false;
				}
			}
		}
		if(kbc_buffer != NULL) {
			if(!kbc_empty) {
				enter_key_buf_lock();
				while(!kbc_buffer->empty()) {
					int key_data = kbc_buffer->read();
					if(!((key_data >> 16) & 0x80)) {
						pcbios_set_key_buffer((UINT8)(key_data & 0xff), (UINT8)((key_data >> 8) & 0xff));
						kbd_read_data(); // clear OUTBF
						buf_empty = false; //pcbios_is_key_buffer_empty();
						key_port_read = false;
						break;
					}
				}
				leave_key_buf_lock();
			}
		}
	}
	return(!buf_empty);
}

/* ----------------------------------------------------------------------------
	MS-DOS virtual machine
---------------------------------------------------------------------------- */

void msdos_psp_set_file_table(int fd, UINT8 value, int psp_seg);
int msdos_psp_get_file_table(int fd, int psp_seg);
void msdos_putch(UINT8 data, unsigned int_num, UINT8 reg_ah);
void msdos_putch_noredir(UINT8 data, unsigned int_num, UINT8 reg_ah);
void msdos_putch_fast(UINT8 data, unsigned int_num, UINT8 reg_ah);
void msdos_putch_tmp(UINT8 data, unsigned int_num, UINT8 reg_ah);
const char *msdos_short_path(const char *path);
const char *msdos_short_full_path(const char *path);
const char *msdos_short_full_dir(const char *path);
inline bool msdos_is_valid_drive(int drv);
inline bool msdos_is_removable_drive(int drv);
inline bool msdos_is_cdrom_drive(int drv);
inline bool msdos_is_remote_drive(int drv);
bool msdos_is_subst_drive(int drv);
const char *msdos_comspec_value(int env_seg);
const char *msdos_comspec_path(int env_seg);
void pcbios_update_cursor_position();
int pcbios_update_drive_param(int drive_num, int force_update);

// dummy routine initialization is moved here so that DUMMY_XXX will be defined before they are referred

void msdos_dummy_routine_init()
{
	// IRQ 12 routine (mouse)
#define DUMMY_IRQ_MOUSE 0x00
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 0] = 0xcd; // int 44h (dummy)
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 1] = 0x44;
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 2] = 0x9a; // call far mouse
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 3] = 0xff;
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 4] = 0xff;
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 5] = 0xff;
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 6] = 0xff;
//	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 7] = 0xcd; // int 45h (dummy)
//	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 8] = 0x45;
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 7] = 0xcd; // int 46h (dummy)
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 8] = 0x46;
	mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 9] = 0xcf; // iret
#define DUMMY_IRQ_MOUSE_SIZE 10
	
	// case map routine
#define DUMMY_CASE_MAP (DUMMY_IRQ_MOUSE + DUMMY_IRQ_MOUSE_SIZE)
	mem[DUMMY_TOP + DUMMY_CASE_MAP + 0] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_CASE_MAP + 1] = 0x40;
	mem[DUMMY_TOP + DUMMY_CASE_MAP + 2] = 0xcb; // retf
#define DUMMY_CASE_MAP_SIZE 3
	
	// font read routine
#define DUMMY_READ_FONT_IMG (DUMMY_CASE_MAP + DUMMY_CASE_MAP_SIZE)
	mem[DUMMY_TOP + DUMMY_READ_FONT_IMG + 0] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_READ_FONT_IMG + 1] = 0x40;
	mem[DUMMY_TOP + DUMMY_READ_FONT_IMG + 2] = 0xcb; // retf
#define DUMMY_READ_FONT_IMG_SIZE 3
	
	// error message read routine
#define DUMMY_READ_ERR_MSG (DUMMY_READ_FONT_IMG + DUMMY_READ_FONT_IMG_SIZE)
	mem[DUMMY_TOP + DUMMY_READ_ERR_MSG + 0] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_READ_ERR_MSG + 1] = 0x40;
	mem[DUMMY_TOP + DUMMY_READ_ERR_MSG + 2] = 0xcb; // retf
#define DUMMY_READ_ERR_MSG_SIZE 3
	
	// dummy loop to wait BIOS/DOS service is done
#define DUMMY_WAIT_SERVICE (DUMMY_READ_ERR_MSG + DUMMY_READ_ERR_MSG_SIZE)
	mem[DUMMY_TOP + DUMMY_WAIT_SERVICE + 0] = 0xe6; // out f7h, al
	mem[DUMMY_TOP + DUMMY_WAIT_SERVICE + 1] = 0xf7;
	mem[DUMMY_TOP + DUMMY_WAIT_SERVICE + 2] = 0x78; // js/jns -4
	mem[DUMMY_TOP + DUMMY_WAIT_SERVICE + 3] = 0xfc;
	mem[DUMMY_TOP + DUMMY_WAIT_SERVICE + 4] = 0xcb; // retf
#define DUMMY_WAIT_SERVICE_SIZE 5
	
	// IRQ 0 routine (system timer)
#define DUMMY_IRQ_SYS_TIMER (DUMMY_WAIT_SERVICE + DUMMY_WAIT_SERVICE_SIZE)
	mem[DUMMY_TOP + DUMMY_IRQ_SYS_TIMER + 0] = 0xcd; // int 1ch
	mem[DUMMY_TOP + DUMMY_IRQ_SYS_TIMER + 1] = 0x1c;
	mem[DUMMY_TOP + DUMMY_IRQ_SYS_TIMER + 2] = 0xea; // jmp far (IRET_TOP >> 4):0008
	mem[DUMMY_TOP + DUMMY_IRQ_SYS_TIMER + 3] = 0x08;
	mem[DUMMY_TOP + DUMMY_IRQ_SYS_TIMER + 4] = 0x00;
	mem[DUMMY_TOP + DUMMY_IRQ_SYS_TIMER + 5] = ((IRET_TOP >> 4)     ) & 0xff;
	mem[DUMMY_TOP + DUMMY_IRQ_SYS_TIMER + 6] = ((IRET_TOP >> 4) >> 8) & 0xff;
#define DUMMY_IRQ_SYS_TIMER_SIZE 7
	
	// alter page map and call routine
#define DUMMY_ALT_PAGE_MAP (DUMMY_IRQ_SYS_TIMER + DUMMY_IRQ_SYS_TIMER_SIZE)
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 0] = 0x9a; // call far
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 1] = 0xff;
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 2] = 0xff;
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 3] = 0xff;
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 4] = 0xff;
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 5] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 6] = 0x40;
	mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 7] = 0xcb; // retf
#define DUMMY_ALT_PAGE_MAP_SIZE 8
	
	// call int 29h routine
#define DUMMY_INT_29H (DUMMY_ALT_PAGE_MAP + DUMMY_ALT_PAGE_MAP_SIZE)
	mem[DUMMY_TOP + DUMMY_INT_29H + 0] = 0xcd; // int 29h
	mem[DUMMY_TOP + DUMMY_INT_29H + 1] = 0x29;
	mem[DUMMY_TOP + DUMMY_INT_29H + 2] = 0xcb; // retf
#define DUMMY_INT_29H_SIZE 3
	
	// VTD VxD API routine
#define DUMMY_VXD_VTD (DUMMY_INT_29H + DUMMY_INT_29H_SIZE)
	mem[DUMMY_TOP + DUMMY_VXD_VTD + 0] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_VXD_VTD + 1] = 0x40;
	mem[DUMMY_TOP + DUMMY_VXD_VTD + 2] = 0xcb; // retf
#define DUMMY_VXD_VTD_SIZE 3

	// SHELL VxD API routine
#define DUMMY_VXD_SHELL (DUMMY_VXD_VTD + DUMMY_VXD_VTD_SIZE)
	mem[DUMMY_TOP + DUMMY_VXD_SHELL + 0] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_VXD_SHELL + 1] = 0x40;
	mem[DUMMY_TOP + DUMMY_VXD_SHELL + 2] = 0xcb; // retf
#define DUMMY_VXD_SHELL_SIZE 3
	
	// call int 23h routine
#define DUMMY_INT_23H (DUMMY_VXD_SHELL + DUMMY_VXD_SHELL_SIZE)
	mem[DUMMY_TOP + DUMMY_INT_23H + 0] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_INT_23H + 1] = 0x40;
	mem[DUMMY_TOP + DUMMY_INT_23H + 2] = 0xcd; // int 23h
	mem[DUMMY_TOP + DUMMY_INT_23H + 3] = 0x23;
	mem[DUMMY_TOP + DUMMY_INT_23H + 4] = 0xcd; // int 40h (dummy)
	mem[DUMMY_TOP + DUMMY_INT_23H + 5] = 0x40;
	mem[DUMMY_TOP + DUMMY_INT_23H + 6] = 0xcb; // retf
#define DUMMY_INT_23H_SIZE 7
	
#if defined(_MSC_VER) && (_MSC_VER >= 1600)
	static_assert((DUMMY_INT_23H + DUMMY_INT_23H_SIZE) <= DUMMY_SIZE, "DUMMY_SIZE not enough!");
#endif
}

// process info

process_t *msdos_process_info_create(UINT16 psp_seg, const char *path)
{
	for(int i = 0; i < MAX_PROCESS; i++) {
		if(process_table[i].psp == 0 || process_table[i].psp == psp_seg) {
			memset(&process_table[i], 0, sizeof(process_t));
			process_table[i].psp = psp_seg;
			process_table[i].own_psp = psp_seg;

			my_strcpy_s(process_table[i].module_dir, sizeof(process_table[i].module_dir), msdos_short_full_dir(path));
//#ifdef USE_DEBUGGER
			my_strcpy_s(process_table[i].module_path, sizeof(process_table[i].module_path), path);
//#endif
			process_table[i].dta.w.l = 0x80;
			process_table[i].dta.w.h = psp_seg;
			process_table[i].switchar = '/';
			process_table[i].max_files = max_files;
			for(int j = 20; j < MAX_FILES; j++) {
				process_table[i].file_table[j - 20] = 0xff;
			}
			process_table[i].parent_int_10h_feh_called = int_10h_feh_called;
			process_table[i].parent_int_10h_ffh_called = int_10h_ffh_called;
			process_table[i].parent_ds = CPU_DS;
			process_table[i].parent_es = CPU_ES;
			process_table[i].parent_bp = CPU_BP;
			process_table[i].parent_si = CPU_SI;
			process_table[i].parent_di = CPU_DI;

			return(&process_table[i]);
		}
	}
	fatalerror("too many processes\n");
	return(NULL);
}

process_t *msdos_process_info_get(UINT16 psp_seg, bool show_error = true)
{
	for(int i = 0; i < MAX_PROCESS; i++) {
		if(process_table[i].psp == psp_seg) {
			return(&process_table[i]);
		}
	}
	if(show_error) {
		// a PSP a DOS extender made for its program (DOSXNT: int 21h 50h,
		// 55h) is no process of ours: it belongs to the process its parent
		// PSPs lead to
		UINT16 seg = psp_seg;
		for(int depth = 0; depth < 8 && seg != 0 && ((UINT32)seg << 4) < MEMORY_END; depth++) {
			UINT16 parent = ((psp_t *)(mem + ((UINT32)seg << 4)))->parent_psp;
			if(parent == seg) {
				break;
			}
			seg = parent;
			for(int i = 0; i < MAX_PROCESS; i++) {
				if(process_table[i].psp == seg) {
					return(&process_table[i]);
				}
			}
		}
		fatalerror("invalid psp address\n");
	}
	return(NULL);
}

void msdos_sda_update(int psp_seg)
{
	sda_t *sda = (sda_t *)(mem + SDA_TOP);
	
	for(int i = 0; i < MAX_PROCESS; i++) {
		if(process_table[i].psp == psp_seg) {
			sda->switchar = process_table[i].switchar;
			sda->current_dta.w.l = process_table[i].dta.w.l;
			sda->current_dta.w.h = process_table[i].dta.w.h;
			sda->current_psp = process_table[i].psp;
			break;
		}
	}
	sda->malloc_strategy = malloc_strategy;
	sda->return_code = retval;
	sda->current_drive = _getdrive();
}

// DTA info

void msdos_dta_info_init()
{
	for(int i = 0; i < MAX_DTAINFO; i++) {
		dtalist[i].find_handle = INVALID_HANDLE_VALUE;
	}
}

static bool msdos_dta_info_clean()
{
	find_t *dta;
	bool ret = false;
	for(int i = 0; i < MAX_DTAINFO; i++) {
		if(dtalist[i].dta > EMB_TOP) {
			ret = true;
			FindClose(dtalist[i].find_handle);
			dtalist[i].find_handle = INVALID_HANDLE_VALUE;
		} else {
			dta = (find_t *)(mem + dtalist[i].dta);
			if(dta->find_magic != FIND_MAGIC) {
				ret = true;
				FindClose(dtalist[i].find_handle);
				dtalist[i].find_handle = INVALID_HANDLE_VALUE;
			}
		}
	}
	return ret;
}

dtainfo_t *msdos_dta_info_get(UINT16 psp_seg, UINT32 dta_laddr)
{
	dtainfo_t *free_dta = NULL;
	for(int i = 0; i < MAX_DTAINFO; i++) {
		if(dtalist[i].find_handle == INVALID_HANDLE_VALUE) {
			if(free_dta == NULL) {
				free_dta = &dtalist[i];
			}
		} else if(dta_laddr < LFN_DTA_LADDR && dtalist[i].dta == dta_laddr) {
			return(&dtalist[i]);
		}
	}
	if(free_dta) {
		free_dta->psp = psp_seg;
		free_dta->dta = dta_laddr;
		return(free_dta);
	}
	if(msdos_dta_info_clean()) {
		return msdos_dta_info_get(psp_seg, dta_laddr);
	}
	fatalerror("too many dta\n");
	return(NULL);
}

void msdos_dta_info_free(UINT16 psp_seg)
{
	for(int i = 0; i < MAX_DTAINFO; i++) {
		if(dtalist[i].psp == psp_seg && dtalist[i].find_handle != INVALID_HANDLE_VALUE) {
			FindClose(dtalist[i].find_handle);
			dtalist[i].find_handle = INVALID_HANDLE_VALUE;
		}
	}
}

bool msdos_cds_update(int drv)
{
	cds_t *cds = (cds_t *)(mem + CDS_TOP + sizeof(cds_t) * drv);
	bool valid_drive = msdos_is_valid_drive(drv);
	bool need_to_chdir = false;
	
	memset(cds, 0, 88);
	
	if(valid_drive) {
		char path[MAX_PATH];
		if(msdos_is_remote_drive(drv)) {
			cds->drive_attrib = 0xc000;	// network drive
		} else if(msdos_is_subst_drive(drv)) {
			cds->drive_attrib = 0x5000;	// subst drive
		} else {
			cds->drive_attrib = 0x4000;	// physical drive
		}
		if(my_getdcwd(drv + 1, path, MAX_PATH) != NULL) {
			my_strcpy_s(cds->path_name, sizeof(cds->path_name), msdos_short_path(path));
		}
	}
	if(cds->path_name[0] == '\0') {
		my_snprintf(cds->path_name, sizeof(cds->path_name), "%c:\\", 'A' + drv);
		need_to_chdir = valid_drive; // this may not be current directory of this drive
	}
	cds->dpb_ptr.w.h = DPB_TOP >> 4;
	cds->dpb_ptr.w.l = (UINT16)(sizeof(dpb_t) * drv);
	cds->word_1 = cds->word_2 = 0xffff;
	cds->word_3 = 0xffff; // stored user data from INT 21/AX=5F03h if this is network drive
	cds->bs_offset = 2;
	
	return(need_to_chdir);
}

// NLS information tables

// uppercase table (func 6502h)
void msdos_upper_table_update()
{
	*(UINT16 *)(mem + UPPERTABLE_TOP) = 0x80;
	for(unsigned i = 0; i < 0x80; ++i) {
		UINT8 c[4];
		*(UINT32 *)c = 0;		// reset internal conversion state
		CharUpperBuffA((LPSTR)c, 4);	// (workaround for MBCS codepage)
		c[0] = 0x80 + i;
		DWORD rc = CharUpperBuffA((LPSTR)c, 1);
		mem[UPPERTABLE_TOP + 2 + i] = (rc == 1 && c[0]) ? c[0] : 0x80 + i;
	}
}

// lowercase table (func 6503h)
void msdos_lower_table_update()
{
	*(UINT16 *)(mem + LOWERTABLE_TOP) = 0x80;
	for(unsigned i = 0; i < 0x80; ++i) {
		UINT8 c[4];
		*(UINT32 *)c = 0;		// reset internal conversion state
		CharLowerBuffA((LPSTR)c, 4);	// (workaround for MBCS codepage)
		c[0] = 0x80 + i;
		DWORD rc = CharLowerBuffA((LPSTR)c, 1);
		mem[LOWERTABLE_TOP + 2 + i] = (rc == 1 && c[0]) ? c[0] : 0x80 + i;
	}
}

// filename uppercase table (func 6504h)
void msdos_filename_upper_table_init()
{
	// depended on (file)system, not on active codepage
	// temporary solution: just filling data
	*(UINT16 *)(mem + FILENAME_UPPERTABLE_TOP) = 0x80;
	for(unsigned i = 0; i < 0x80; ++i) {
		mem[FILENAME_UPPERTABLE_TOP + 2 + i] = 0x80 + i;
	}
}

// filaname terminator table (func 6505h)
void msdos_filename_terminator_table_init()
{
	const char illegal_chars[] = ".\"/\\[]:|<>+=;,";	// for standard MS-DOS fs.
	UINT8 *data = mem + FILENAME_TERMINATOR_TOP;
	
	data[2] = 1;		// marker? (permissible character value)
	data[3] = 0x00;		// 00h...FFh
	data[4] = 0xff;
	data[5] = 0;		// marker? (excluded character)
	data[6] = 0x00;		// 00h...20h
	data[7] = 0x20;
	data[8] = 2;		// marker? (illegal characters for filename)
	data[9] = (UINT8)strlen(illegal_chars);
	memcpy(data + 10, illegal_chars, data[9]);
	
	// total length
	*(UINT16 *)data = (10 - 2) + data[9];
}

// collating table (func 6506h)
void msdos_collating_table_update()
{
	// temporary solution: just filling data
	*(UINT16 *)(mem + COLLATING_TABLE_TOP) = 0x100;
	for(unsigned i = 0; i < 256; ++i) {
		mem[COLLATING_TABLE_TOP + 2 + i] = i;
	}
}

// dbcs

void msdos_dbcs_table_update()
{
	UINT8 dbcs_data[DBCS_SIZE];
	CPINFO info;
	
	memset(dbcs_data, 0, sizeof(dbcs_data));
	
	if(GetCPInfo(code_page_to_win32(active_code_page), &info) != 0 && info.MaxCharSize != 1) {
		for(int i = 0;; i += 2) {
			UINT8 lo = info.LeadByte[i + 0];
			UINT8 hi = info.LeadByte[i + 1];
			dbcs_data[2 + i + 0] = lo;
			dbcs_data[2 + i + 1] = hi;
			if(lo == 0 && hi == 0) {
				dbcs_data[0] = i + 2;
				break;
			}
		}
	} else {
		dbcs_data[0] = 2;	// ???
	}
	memcpy(mem + DBCS_TOP, dbcs_data, sizeof(dbcs_data));
	is_dbcs_cp = info.MaxCharSize == 2;
}

void msdos_dbcs_table_finish()
{
	// we will restore code pages later in main(), so we don't need to do here :-)
#if 0
	if(system_code_page != get_multibyte_code_page()) {
		set_multibyte_code_page(system_code_page);
	}
	if(console_code_page != get_input_code_page()) {
		set_input_code_page(console_code_page);
		set_output_code_page(console_code_page);
	}
#endif
}

void msdos_nls_tables_init()
{
	active_code_page = console_code_page = get_input_code_page();
	system_code_page = get_multibyte_code_page();
	
	if(active_code_page != system_code_page) {
		if(set_multibyte_code_page(active_code_page) != 0) {
			active_code_page = system_code_page;
		}
	}
	
	msdos_upper_table_update();
	msdos_lower_table_update();
	msdos_filename_terminator_table_init();
	msdos_filename_upper_table_init();
	msdos_collating_table_update();
	msdos_dbcs_table_update();
}

void msdos_nls_tables_update()
{
	msdos_dbcs_table_update();
	msdos_upper_table_update();
	msdos_lower_table_update();
//	msdos_collating_table_update();
}

int msdos_lead_byte_check(UINT8 code)
{
	UINT8 *dbcs_table = mem + DBCS_TABLE;
	
	for(int i = 0;; i += 2) {
		UINT8 lo = dbcs_table[i + 0];
		UINT8 hi = dbcs_table[i + 1];
		if(lo == 0 && hi == 0) {
			break;
		}
		if(lo <= code && code <= hi) {
			return(1);
		}
	}
	return(0);
}

int msdos_ctrl_code_check(UINT8 code, unsigned int_num, UINT8 reg_ah)
{
//	if(active_code_page != 437) {
		if(int_num == 0x21 && (reg_ah == 0x0a || reg_ah == 0x3f)) {
			return (code >= 0x01 && code <= 0x1a && code != 0x07 && code != 0x08 && code != 0x09 && code != 0x0a && code != 0x0d);
		}
//	}
	return 0;
}

int msdos_symbol_code_check(UINT8 code, unsigned int_num, UINT8 reg_ah)
{
/*
 note for tables:
   --  means outpus as normal symbol (show AS IS)
   ++  means that is control/special symbol

                           ----------------------------------------------
     MSDOS 6.20            |                ASCII codes                 |
     WinXP NTVDM           | \0 | \a | \b | \t | \n | \r | ^Z | ^[ |    |
                           |0x00|0x07|0x08|0x09|0x0A|0x0D|0x1A|0x1B|0xFF|
 ------------------------------------------------------------------------
 | Fn 02h Int 21h          | ?  | ++ | ++ | ++ | ++ | ++ | -- | -- | -- |
 | Fn 06h Int 21h          | ?  | ++ | ++ | -- | ++ | ++ | -- | -- | ++ |
 | Fn 40h Int 21h          | ?  | ++ | ++ | ++ | ++ | ++ | ++ | -- | -- |
 ------------------------------------------------------------------------
 | Int 29h                 | ?  | ++ | ++ | -- | ++ | ++ | -- | -- | -- |
 ------------------------------------------------------------------------
 | Fn 0Ah Int 10h (BIOS)   | -- | -- | -- | -- | -- | -- | -- | -- | -- |
 ------------------------------------------------------------------------
*/
//	if(active_code_page == 437) {
		if(code == 0x1b && ansi_sys) {
			return 0;
		}
		if(int_num == 0x21) {
			if(reg_ah == 0x02) {
				return (code == 0x1a || code == 0x1b || code == 0xff);
			} else if(reg_ah == 0x06) {
				return (code == 0x09 || code == 0x1a || code == 0x1b);
			} else if(reg_ah == 0x40) {
				return (code == 0x1b || code == 0xff);
			}
		} else if(int_num == 0x29) {
			return (code == 0x09 || code == 0x1a || code == 0x1b || code == 0xff);
		}
//	}
	return 0;
}

int msdos_kanji_2nd_byte_check(UINT8 *buf, int n)
{
	int is_kanji_1st = 0;
	int is_kanji_2nd = 0;
	
	for(int p = 0;; p++) {
		if(is_kanji_1st) {
			is_kanji_1st = 0;
			is_kanji_2nd = 1;
		} else if(msdos_lead_byte_check(buf[p])) {
			is_kanji_1st = 1;
		}
		if(p == n) {
			return(is_kanji_2nd);
		}
		is_kanji_2nd = 0;
	}
}

char *msdos_strupr(char *str)
{
	for(int i = 0, is_lead_byte = 0; str[i] != '\0'; i++) {
		UINT8 c = str[i];
		if(is_lead_byte) {
			is_lead_byte = 0;
		} else if(msdos_lead_byte_check(c)) {
			is_lead_byte = 1;
		} else if(c >= 'a' && c <= 'z') {
			str[i] = (str[i] - 'a') + 'A';
		}
	}
	return(str);
}

// file control

const char *msdos_remove_double_quote(const char *path)
{
	static char tmp[MAX_PATH];
	
	if(strlen(path) >= 2 && path[0] == '"' && my_str_endswith(path, '"')) {
		my_strcpy_s(tmp, sizeof(tmp), path + 1);
		if(my_str_endswith(tmp, '"')) tmp[strlen(tmp) - 1] = '\0';
	} else {
		my_strcpy_s(tmp, sizeof(tmp), path);
	}
	return(tmp);
}

const wchar_t *msdos_remove_double_quote(const wchar_t *path)
{
	static wchar_t tmp[MAX_PATH];
	
	if(wcslen(path) >= 2 && path[0] == L'"' && my_wcstr_endswith(path, L'"')) {
		my_wcscpy_s(tmp, array_length(tmp), path + 1);
		if(my_wcstr_endswith(tmp, L'"')) tmp[wcslen(tmp) - 1] = L'\0';
	} else {
		my_wcscpy_s(tmp, array_length(tmp), path);
	}
	return(tmp);
}

const char *msdos_remove_end_separator(const char *path)
{
	static char tmp[MAX_PATH];
	
	my_strcpy_s(tmp, sizeof(tmp), path);
	
	// for example "C:\" case, the end separator should not be removed
	if(strlen(tmp) > 3 && my_str_endswith(tmp, '\\')) {
		tmp[strlen(tmp) - 1] = '\0';
	}
	return(tmp);
}

const wchar_t *msdos_remove_end_separator(const wchar_t *path)
{
	static wchar_t tmp[MAX_PATH];
	
	my_wcscpy_s(tmp, array_length(tmp), path);
	
	// for example "C:\" case, the end separator should not be removed
	if(wcslen(tmp) > 3 && my_wcstr_endswith(tmp, L'\\')) {
		tmp[wcslen(tmp) - 1] = L'\0';
	}
	return(tmp);
}

const char *msdos_combine_path(const char *dir, const char *file)
{
	static char tmp[MAX_PATH];
	const char *tmp_dir = msdos_remove_double_quote(dir);
	
	if(strlen(tmp_dir) == 0) {
		my_strcpy_s(tmp, sizeof(tmp), file);
	} else if(my_str_endswith(tmp_dir, '\\')) {
		my_snprintf(tmp, sizeof(tmp), "%s%s", tmp_dir, file);
	} else {
		my_snprintf(tmp, sizeof(tmp), "%s\\%s", tmp_dir, file);
	}
	return(tmp);
}

const char *msdos_trimmed_path(const char *path, int lfn = 0, int dir = 0);

const char *msdos_trimmed_path(const char *path, int lfn, int dir)
{
	static char tmp[MAX_PATH];
	psp_t *psp = (psp_t *)(mem + (current_psp << 4));
	
	if(lfn) {
		my_strcpy_s(tmp, sizeof(tmp), path);
	} else {
		// remove space in the path
		const char *src = path;
		char *dst = tmp;
		
		while(*src != '\0') {
			if(msdos_lead_byte_check(*src)) {
				*dst++ = *src++;
				*dst++ = *src++;
			} else if(*src != ' ') {
				*dst++ = *src++;
			} else {
				src++;	// skip space
			}
		}
		*dst = '\0';
	}
	if(_stricmp(tmp, msdos_comspec_value(psp->env_seg)) == 0) {
		// redirect C:\COMMAND.COM to comspec_path
		my_strcpy_s(tmp, sizeof(tmp), msdos_comspec_path(psp->env_seg));
	} else if(is_vista_or_later && my_access(tmp, 0) != 0 && !dir) {
		// redirect new files (without wildcards) in C:\ to %TEMP%, since C:\ is not usually writable
		static int root_drive_protected = -1;
		char temp[MAX_PATH], name[MAX_PATH], *name_temp = NULL;
		dos_info_t *dos_info = (dos_info_t *)(mem + DOS_INFO_TOP);
		
		if(MyGetFullPathNameA(tmp, MAX_PATH, temp, &name_temp) != 0 &&
		   name_temp != NULL && my_strstr(name_temp, "?") == NULL && my_strstr(name_temp, "*") == NULL) {
			my_strcpy_s(name, sizeof(name), name_temp);
			name_temp[0] = '\0';
			
			if((temp[0] == 'A' + dos_info->boot_drive - 1 || temp[0] == 'a' + dos_info->boot_drive - 1) &&
			   (temp[1] == ':') && (temp[2] == '\\' || temp[2] == '/') && (temp[3] == '\0')) {
				if(root_drive_protected == -1) {
					FILE *fp = NULL;
					
					my_snprintf(temp, sizeof(temp), "%c:\\MS-DOS_Player.$$$", 'A' + dos_info->boot_drive - 1);
					root_drive_protected = 1;
					try {
						if((fp = my_fopen(temp, "w")) != NULL) {
							if(fprintf(fp, "TEST") == 4) {
								root_drive_protected = 0;
							}
						}
					} catch(...) {
					}
					if(fp != NULL) {
						fclose(fp);
					}
					if(my_access(temp, 0) == 0) {
						my_remove(temp);
					}
				}
				if(root_drive_protected == 1) {
					if(GetEnvironmentVariableA("TEMP", temp, MAX_PATH) != 0 ||
					   GetEnvironmentVariableA("TMP",  temp, MAX_PATH) != 0) {
						my_strcpy_s(tmp, sizeof(tmp), msdos_combine_path(temp, name));
					}
				}
			}
		}
	}
	return(tmp);
}

const char *msdos_get_multiple_short_path(const char *src, bool only_existing_path)
{
	// "LONGPATH\";"LONGPATH\";"LONGPATH\" to SHORTPATH;SHORTPATH;SHORTPATH
	static char env_path[ENV_SIZE];
	const char *sep = NULL;
	char token[MAX_PATH];
	char temp_path[MAX_PATH];
	char short_path[MAX_PATH];
	
	env_path[0] = '\0';
	
	while(src != NULL && *src != '\0') {
		if((sep = my_strchr(src, ';')) != NULL) {
			int len = sep - src;
			memcpy(token, src, len);
			token[len] = '\0';
			src = sep + 1;
		} else {
			my_strcpy_s(token, sizeof(token), src);
			src += strlen(src);
		}
		if(token[0] != '\0') {
			const char *path = msdos_remove_double_quote(token);
			if(path != NULL && *path != '\0') {
				if(is_windows_x64 && _strnicmp(path + 1, ":\\Windows\\System32", 18) == 0) {
					my_snprintf(temp_path, sizeof(temp_path), "%c:\\WINDOWS\\SYSWOW64%s", path[0], path + 19);
					if(my_access(temp_path, 0) == 0) {
						path = temp_path;
					}
				}
				if(my_access(path, 0) == 0) {
					if(MyGetShortPathNameA(path, short_path, MAX_PATH) == 0) {
						path = msdos_remove_end_separator(path);
					} else {
						msdos_strupr(short_path);
						path = msdos_remove_end_separator(short_path);
					}
				} else if(only_existing_path) {
					continue;
				}
				if(env_path[0] != '\0') {
					my_strcat_s(env_path, sizeof(env_path), ";");
				}
				my_strcat_s(env_path, sizeof(env_path), path);
			}
		}
	}
	return(env_path);
}

const char *msdos_get_multiple_short_path(const char *src)
{
	return msdos_get_multiple_short_path(src, true);
}

const char *msdos_get_multiple_short_path(const wchar_t *src, bool only_existing_path)
{
	// "LONGPATH\";"LONGPATH\";"LONGPATH\" to SHORTPATH;SHORTPATH;SHORTPATH
	static char env_path[ENV_SIZE];
	const wchar_t *sep = NULL;
	wchar_t token[MAX_PATH];
	wchar_t temp_path[MAX_PATH];
	wchar_t short_path[MAX_PATH];
	char ansi_path[MAX_PATH];
	UINT uCodePage = GetFileApisCP();
	
	env_path[0] = '\0';
	
	while(src != NULL && *src != L'\0') {
		if((sep = wcschr(src, L';')) != NULL) {
			int len = sep - src;
			memcpy(token, src, sizeof(wchar_t) * len);
			token[len] = L'\0';
			src = sep + 1;
		} else {
			my_wcscpy_s(token, array_length(token), src);
			src += wcslen(src);
		}
		if(token[0] != L'\0') {
			const wchar_t *path = msdos_remove_double_quote(token);
			if(path != NULL && *path != L'\0') {
				if(is_windows_x64 && _wcsnicmp(path + 1, L":\\Windows\\System32", 18) == 0) {
					swprintf(temp_path, L"%c:\\WINDOWS\\SYSWOW64%s", path[0], path + 19);
					if(_waccess(temp_path, 0) == 0) {
						path = temp_path;
					}
				}
				if(_waccess(path, 0) == 0) {
					if(MyGetShortPathNameW(path, short_path, MAX_PATH) == 0) {
						path = msdos_remove_end_separator(path);
					} else {
						_wcsupr(short_path);
						path = msdos_remove_end_separator(short_path);
					}
				} else if(only_existing_path) {
					continue;
				}
				if(env_path[0] != '\0') {
					my_strcat_s(env_path, sizeof(env_path), ";");
				}
				WideCharToMultiByte(uCodePage, 0, path, -1, ansi_path, MAX_PATH, NULL, NULL);
				my_strcat_s(env_path, sizeof(env_path), ansi_path);
			}
		}
	}
	return(env_path);
}

const char *msdos_get_multiple_short_path(const wchar_t *src)
{
	return msdos_get_multiple_short_path(src, true);
}

bool match(const char *text, const char *pattern)
{
	// http://www.prefield.com/algorithm/string/wildcard.html
	switch(*pattern) {
	case '\0':
		return !*text;
	case '*':
		return match(text, pattern + 1) || (*text && match(text + 1, pattern));
	case '?':
		return *text && match(text + 1, pattern + 1);
	default:
		return (*text == *pattern) && match(text + 1, pattern + 1);
	}
}

bool msdos_match_volume_label(const char *path, const char *volume)
{
	const char *p = NULL;
	
	if(!*volume) {
		return false;
	} else if((p = my_strchr(path, ':')) != NULL) {
		return msdos_match_volume_label(p + 1, volume);
	} else if((p = my_strchr(path, '\\')) != NULL) {
		return msdos_match_volume_label(p + 1, volume);
	} else if((p = my_strchr(path, '.')) != NULL) {
		char tmp[MAX_PATH];
		my_snprintf(tmp, sizeof(tmp), "%.*s%s", (int)(p - path), path, p + 1);
		return match(volume, tmp);
	} else {
		return match(volume, path);
	}
}

void msdos_init_fcb_in_psp(fcb_t *fcb, const char *argv)
{
	fcb->drive = 0;
	memset(fcb->file_name, 0x20, 11);
	fcb->current_block = fcb->record_size = 0;
	
	if(argv) {
		const char *path = msdos_remove_double_quote(argv);
		char tmp[MAX_PATH], *name, *ext;
		if(strlen(path) >= 2 && path[1] == ':') {
			if(path[0] >= 'a' && path[0] <= 'z') {
				fcb->drive = path[0] - 'a' + 1;
			} else if(path[0] >= 'A' && path[0] <= 'Z') {
				fcb->drive = path[0] - 'A' + 1;
			}
		}
		my_strcpy_s(tmp, sizeof(tmp), msdos_short_full_path(path));
		if((name = my_strrchr(tmp, '\\')) != NULL) {
			name++;
		} else {
			name = tmp;
		}
		if((ext = my_strrchr(name, '.')) != NULL) {
			*ext++ = '\0';
			memcpy(fcb->file_name + 8, ext, min(strlen(ext), 3));
		}
		memcpy(fcb->file_name, name, min(strlen(name), 8));
	}
}

const char *msdos_fcb_path(fcb_t *fcb)
{
	static char tmp[MAX_PATH];
	char name[9], ext[4];
	
	memset(name, 0, sizeof(name));
	memcpy(name, fcb->file_name, 8);
	strcpy(name, msdos_trimmed_path(name));
	
	memset(ext, 0, sizeof(ext));
	memcpy(ext, fcb->file_name + 8, 3);
	strcpy(ext, msdos_trimmed_path(ext));
	
	if(name[0] == '\0') {
		strcpy(name, "*");
	} else {
		for(int i = 0; i < 8; i++) {
			if(strncmp(name + i, "????????", 8 - i) == 0) {
				strcpy(name + i, "*");
				break;
			}
		}
	}
	if(ext[0] == '\0') {
		my_strcpy_s(tmp, sizeof(tmp), name);
	} else {
		for(int i = 0; i < 3; i++) {
			if(strncmp(ext + i, "???", 3 - i) == 0) {
				strcpy(ext + i, "*");
				break;
			}
		}
		my_snprintf(tmp, sizeof(tmp), "%s.%s", name, ext);
	}
	return(tmp);
}

void msdos_set_fcb_path(fcb_t *fcb, const char *path)
{
	char tmp[MAX_PATH], *ext;
	
	my_strcpy_s(tmp, sizeof(tmp), path);
	msdos_strupr(tmp);
	memset(fcb->file_name, 0x20, 8 + 3);
	if((ext = my_strrchr(tmp, '.')) != NULL) {
		*ext++ = '\0';
		memcpy(fcb->file_name + 8, ext, min(strlen(ext), 3));
	}
	memcpy(fcb->file_name, tmp, min(strlen(tmp), 8));
}

const char *msdos_short_path(const char *path)
{
	static char tmp[MAX_PATH];
	
	if(MyGetShortPathNameA(path, tmp, MAX_PATH) == 0) {
		my_strcpy_s(tmp, sizeof(tmp), path);
	}
	msdos_strupr(tmp);
	return(tmp);
}

const char *msdos_short_path(const wchar_t *path)
{
	static char tmp[MAX_PATH];
	wchar_t wc_tmp[MAX_PATH];
	UINT uCodePage = GetFileApisCP();
	
	if(MyGetShortPathNameW(path, wc_tmp, MAX_PATH) == 0) {
		my_wcscpy_s(wc_tmp, array_length(wc_tmp), path);
	}
	MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, wc_tmp, -1, tmp, MAX_PATH, NULL, NULL);
	msdos_strupr(tmp);
	return(tmp);
}

const char *msdos_short_name(WIN32_FIND_DATAA *fd)
{
	static char tmp[MAX_PATH];
	
	if(fd->cAlternateFileName[0]) {
		my_strcpy_s(tmp, sizeof(tmp), fd->cAlternateFileName);
	} else {
		my_strcpy_s(tmp, sizeof(tmp), fd->cFileName);
	}
	msdos_strupr(tmp);
	return(tmp);
}

const char *msdos_short_full_path(const char *path)
{
	static char tmp[MAX_PATH];
	char full[MAX_PATH];
	
	// Full works with non-existent files, but Short does not
	if(MyGetFullPathNameA(path, MAX_PATH, full, NULL) != 0) {
		if(MyGetShortPathNameA(full, tmp, MAX_PATH) == 0) {
			my_strcpy_s(tmp, sizeof(tmp), full);
		}
	} else {
		my_strcpy_s(tmp, sizeof(tmp), path);
	}
	msdos_strupr(tmp);
	return(tmp);
}

const char *msdos_short_full_dir(const char *path)
{
	static char tmp[MAX_PATH];
	char *sep = NULL;
	
	my_strcpy_s(tmp, sizeof(tmp), msdos_short_full_path(path));
	
	if((sep = my_strrchr(tmp, '\\')) != NULL) {
		sep[0] = '\0';
	}
	return(tmp);
}

const char *msdos_local_file_path(const char *path, int lfn)
{
	static char trimmed[MAX_PATH];
	char tmp_path[MAX_PATH];
	
	my_strcpy_s(tmp_path, sizeof(tmp_path), path);
	
	// fix lack of null terminator (‚‹´”Å VZ Editor)
	if(strncmp(tmp_path, "$IBMAIAS", 8) == 0) {
		tmp_path[8] = '\0';
	}
	my_strcpy_s(trimmed, sizeof(trimmed), msdos_trimmed_path(tmp_path, lfn));
#if 0
	// I have forgotten the reason of this routine... :-(
	if(my_access(trimmed, 0) != 0) {
		process_t *process = msdos_process_info_get(current_psp);
		static char tmp[MAX_PATH];
		
		my_snprintf(tmp, sizeof(tmp), "%s\\%s", process->module_dir, trimmed);
		if(my_access(tmp, 0) == 0) {
			return(tmp);
		}
	}
#endif
	return(trimmed);
}

const char *msdos_file_name(const char *path)
{
	static char tmp[MAX_PATH];
	const char *sep = my_strrchr(path, '\\');
	
	if(sep) {
		my_strcpy_s(tmp, sizeof(tmp), sep + 1);
	} else {
		my_strcpy_s(tmp, sizeof(tmp), path);
	}
	return(tmp);
}

bool msdos_is_internal_command(const char *command)
{
	const char *table[] = {
		"DIR", /*"CALL",*/ "CHCP", "RENAME", "REN", "ERASE", "DEL", "TYPE", "REM", "COPY", "PAUSE", "DATE", "TIME", "VER", "VOL", "CD", "CHDIR", "MD", "MKDIR", "RD", "RMDIR", "BREAK", "VERIFY", "SET", "PROMPT", "PATH", "EXIT", /*"CTTY",*/ "ECHO", /*"LOCK", "UNLOCK", "GOTO", "SHIFT", "IF", "FOR",*/ "CLS", "TRUENAME", /*"LOADHIGH", "LH", "LFNFOR"*/
	};
	for(int i = 0; i < array_length(table); i++) {
		if(_stricmp(command, table[i]) == 0) {
			return(true);
		}
	}
	if(((command[0] >= 'a' && command[0] <= 'z') || (command[0] >= 'A' && command[0] <= 'Z')) && command[1] == ':' && command[2] == '\0') {
		return(true);
	}
	return false;
}

bool msdos_is_device_path(const char *path)
{
	char full[MAX_PATH], *name;
	
	if(!strnicmp(path, "\\DEV\\", 5)) {
		path += 5;
	}
	if(GetFullPathNameA(path, MAX_PATH, full, &name) != 0) {
		if(_stricmp(full, "\\\\.\\AUX" ) == 0 ||
		   _stricmp(full, "\\\\.\\CON" ) == 0 ||
		   _stricmp(full, "\\\\.\\NUL" ) == 0 ||
		   _stricmp(full, "\\\\.\\PRN" ) == 0 ||
		   _stricmp(full, "\\\\.\\COM1") == 0 ||
		   _stricmp(full, "\\\\.\\COM2") == 0 ||
		   _stricmp(full, "\\\\.\\COM3") == 0 ||
		   _stricmp(full, "\\\\.\\COM4") == 0 ||
		   _stricmp(full, "\\\\.\\COM5") == 0 ||
		   _stricmp(full, "\\\\.\\COM6") == 0 ||
		   _stricmp(full, "\\\\.\\COM7") == 0 ||
		   _stricmp(full, "\\\\.\\COM8") == 0 ||
		   _stricmp(full, "\\\\.\\COM9") == 0 ||
		   _stricmp(full, "\\\\.\\LPT1") == 0 ||
		   _stricmp(full, "\\\\.\\LPT2") == 0 ||
		   _stricmp(full, "\\\\.\\LPT3") == 0 ||
		   _stricmp(full, "\\\\.\\LPT4") == 0 ||
		   _stricmp(full, "\\\\.\\LPT5") == 0 ||
		   _stricmp(full, "\\\\.\\LPT6") == 0 ||
		   _stricmp(full, "\\\\.\\LPT7") == 0 ||
		   _stricmp(full, "\\\\.\\LPT8") == 0 ||
		   _stricmp(full, "\\\\.\\LPT9") == 0) {
			return(true);
		} else if(name != NULL) {
			if(_stricmp(name, "CLOCK$"  ) == 0 ||
			   _stricmp(name, "CONFIG$" ) == 0 ||
			   _stricmp(name, "EMMXXXX0") == 0 ||
//			   _stricmp(name, "SCSIMGR$") == 0 ||
			   _stricmp(name, "$IBMAFNT") == 0 ||
			   _stricmp(name, "$IBMADSP") == 0 ||
			   _stricmp(name, "$IBMAIAS") == 0 ||
			   _stricmp(name, "FP$ATOK6") == 0) {
				return(true);
			}
			// search in the device_t linked list
			if(dos_get_device(name).dw){
				return(true);
			}
		}
	}
	return(false);
}

bool msdos_is_con_path(const char *path)
{
	char full[MAX_PATH];
	
	if(GetFullPathNameA(path, MAX_PATH, full, NULL) != 0) {
		return(_stricmp(full, "\\\\.\\CON") == 0);
	}
	return(false);
}

int msdos_is_comm_path(const char *path)
{
	char full[MAX_PATH];
	
	if(GetFullPathNameA(path, MAX_PATH, full, NULL) != 0) {
		if(_stricmp(full, "\\\\.\\COM1") == 0) {
			return(1);
		} else if(_stricmp(full, "\\\\.\\COM2") == 0) {
			return(2);
		} else if(_stricmp(full, "\\\\.\\COM3") == 0) {
			return(3);
		} else if(_stricmp(full, "\\\\.\\COM4") == 0) {
			return(4);
		}
	}
	return(0);
}

void msdos_set_comm_params(int sio_port, const char *path)
{
	// COM1:{110,150,300,600,1200,2400,4800,9600},{N,O,E,M,S},{8,7,6,5},{1,1.5,2}
	const char *p = NULL;
	
	if((p = my_strstr(path, ":")) != NULL) {
		UINT8 selector = sio_read(sio_port - 1, 3);
		
		// baud rate
		int baud = max(110, min(9600, atoi(p + 1)));
		UINT16 divisor = 115200 / baud;
		
		if((p = my_strstr(p + 1, ",")) != NULL && p[1] != '\0') {
			// parity
			if(p[1] == 'N' || p[1] == 'n') {
				selector = (selector & ~0x38) | 0x00;
			} else if(p[1] == 'O' || p[1] == 'o') {
				selector = (selector & ~0x38) | 0x08;
			} else if(p[1] == 'E' || p[1] == 'e') {
				selector = (selector & ~0x38) | 0x18;
			} else if(p[1] == 'M' || p[1] == 'm') {
				selector = (selector & ~0x38) | 0x28;
			} else if(p[1] == 'S' || p[1] == 's') {
				selector = (selector & ~0x38) | 0x38;
			}
			if((p = my_strstr(p + 1, ",")) != NULL && p[1] != '\0') {
				// word length
				if(p[1] == '8') {
					selector = (selector & ~0x03) | 0x03;
				} else if(p[1] == '7') {
					selector = (selector & ~0x03) | 0x02;
				} else if(p[1] == '6') {
					selector = (selector & ~0x03) | 0x01;
				} else if(p[1] == '5') {
					selector = (selector & ~0x03) | 0x00;
				}
				if((p = my_strstr(p + 1, ",")) != NULL && p[1] != '\0') {
					// stop bits
					float bits = atof(p + 1);
					if(bits > 1.0F) {
						selector |= 0x04;
					} else {
						selector &= ~0x04;
					}
				}
			}
		}
		sio_write(sio_port - 1, 3, selector | 0x80);
		sio_write(sio_port - 1, 0, divisor & 0xff);
		sio_write(sio_port - 1, 1, divisor >> 8);
		sio_write(sio_port - 1, 3, selector);
	}
}

int msdos_is_prn_path(const char *path)
{
	char full[MAX_PATH];
	
	if(GetFullPathNameA(path, MAX_PATH, full, NULL) != 0) {
		if(_stricmp(full, "\\\\.\\PRN") == 0) {
			return(1);
		} else if(_stricmp(full, "\\\\.\\LPT1") == 0) {
			return(1);
		} else if(_stricmp(full, "\\\\.\\LPT2") == 0) {
			return(2);
		} else if(_stricmp(full, "\\\\.\\LPT3") == 0) {
			return(3);
		}
	}
	return(0);
}

inline bool msdos_is_unc_path(const char *path)
{
	return(path != NULL && (path[0] == '\\' || path[0] == '/') && (path[1] == '\\' || path[1] == '/'));
}

inline bool msdos_is_valid_drive(int drv)
{
	return(drv >= 0 && drv < 26 && (GetLogicalDrives() & (1 << drv)) != 0);
}

inline bool msdos_is_removable_drive(int drv)
{
	return(MyGetDriveType(drv) == DRIVE_REMOVABLE);
}

inline bool msdos_is_cdrom_drive(int drv)
{
	return(MyGetDriveType(drv) == DRIVE_CDROM);
}

inline bool msdos_is_remote_drive(int drv)
{
	return(MyGetDriveType(drv) == DRIVE_REMOTE);
}

bool msdos_is_subst_drive(int drv)
{
	char device[] = "A:", path[MAX_PATH];
	
	device[0] = 'A' + drv;
	
	if(QueryDosDeviceA(device, path, MAX_PATH)) {
		if(strncmp(path, "\\??\\", 4) == 0) {
			return(true);
		}
	}
	return(false);
}

bool msdos_is_existing_file(const char *path)
{
	// http://d.hatena.ne.jp/yu-hr/20100317/1268826458
	WIN32_FIND_DATAA fd = {0};
	HANDLE hFind;
	
	if((hFind = MyFindFirstFileA(path, &fd)) != INVALID_HANDLE_VALUE) {
		FindClose(hFind);
		return((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0);
	}
	return(false);
}

bool msdos_is_existing_dir(const char *path)
{
	// http://d.hatena.ne.jp/yu-hr/20100317/1268826458
	WIN32_FIND_DATAA fd = {0};
	HANDLE hFind;
	
	if((hFind = MyFindFirstFileA(path, &fd)) != INVALID_HANDLE_VALUE) {
		FindClose(hFind);
		return((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
	}
	return(false);
}

bool msdos_is_legal_8dot3_name(const wchar_t *name, UINT uCodePage)
{
	typedef BOOLEAN (NTAPI *RtlIsNameLegalDOS8Dot3Function)(PUNICODE_STRING Name, POEM_STRING OemName, PBOOLEAN NameContainsSpaces);
	static RtlIsNameLegalDOS8Dot3Function lpfnRtlIsNameLegalDOS8Dot3 = NULL;
	static bool initialized = false;
	
	if(!initialized) {
		HMODULE hLibrary = GetModuleHandleA("ntdll.dll");
		if(hLibrary != NULL) {
			lpfnRtlIsNameLegalDOS8Dot3 = reinterpret_cast<RtlIsNameLegalDOS8Dot3Function>(::GetProcAddress(hLibrary, "RtlIsNameLegalDOS8Dot3"));
		}
		initialized = true;
	}
	if(lpfnRtlIsNameLegalDOS8Dot3 != NULL) {
		BOOLEAN SpacesInName = FALSE;
		UNICODE_STRING FileNameU;
		BOOL used_default = FALSE;
		char mb_buf[MAX_PATH];
		
		FileNameU.Buffer = const_cast<PWSTR>(name);
		FileNameU.Length = (USHORT)(wcslen(name) * sizeof(wchar_t));
		FileNameU.MaximumLength = FileNameU.Length + sizeof(wchar_t);
		if(lpfnRtlIsNameLegalDOS8Dot3(&FileNameU, NULL, &SpacesInName)) {
			if(MyWideCharToMultiByte(uCodePage, WC_NO_BEST_FIT_CHARS, name, -1, mb_buf, MAX_PATH, NULL, &used_default) > 0 && !used_default) {
				return true;
			}
		}
	}
	return false;
}

int msdos_extract_oem_part(const wchar_t *src, const wchar_t *end, wchar_t *dst, int max_bytes, UINT uCodePage)
{
	int index = 0, bytes = 0;
	for(const wchar_t *p = src; *p != L'\0' && p != end && bytes < max_bytes; ) {
		int len = (IS_HIGH_SURROGATE(*p) && IS_LOW_SURROGATE(*(p + 1))) ? 2 : 1;
		if(*p > 0x20 && *p != 0x7F && wcschr(L"+,.;=[]", *p) == NULL) {
			BOOL used_default = FALSE;
			char mb_buf[8];
			int b = MyWideCharToMultiByte(uCodePage, 0, p, len, mb_buf, sizeof(mb_buf), NULL, &used_default);
			if(b > 0 && !used_default) {
				if(bytes + b > max_bytes) {
					break;
				}
				wchar_t w_buf[4];
				int w_len = MultiByteToWideChar(uCodePage, 0, mb_buf, b, w_buf, 4);
				if(w_len > 0) {
					BOOL valid = TRUE;
					for(int i = 0; i < w_len; i++) {
						if(w_buf[i] <= 0x20 || w_buf[i] == 0x7F || wcschr(L"+,.;=[]", w_buf[i]) != NULL) {
							valid = FALSE;
							break;
						}
					}
					if(valid) {
						for(int i = 0; i < w_len; i++) {
							wchar_t wc = w_buf[i];
							dst[index++] = (wc >= L'a' && wc <= L'z') ? (wc - L'a' + L'A') : wc;
						}
						bytes += b;
					}
				}
			}
		}
		p += len;
	}
	dst[index] = L'\0';
	return bytes;
}

void msdos_generate_8dot3_name(const wchar_t *long_name, wchar_t *short_name, UINT uCodePage, bool is_dir)
{
	UINT32 hash = 2166136261U;
	if(is_dir) {
		hash ^= 0x01;
		hash *= 16777619U;
	}
	for(const wchar_t *p = long_name; *p != L'\0'; p++) {
		wchar_t c = *p;
		CharUpperBuffW(&c, 1);
		hash ^= (UINT8)(c & 0xff);
		hash *= 16777619U;
		hash ^= (UINT8)((c >> 8) & 0xff);
		hash *= 16777619U;
	}
	UINT16 h16 = (UINT16)((hash >> 16) ^ (hash & 0xffff));
	
	const wchar_t *last_dot = wcsrchr(long_name, L'.');
	if(last_dot == long_name) {
		last_dot = NULL;
	}
	wchar_t prefix[8] = {0}, ext[8] = {0};
	int p_bytes = msdos_extract_oem_part(long_name, last_dot, prefix, 2, uCodePage);
	int p_len = (int)wcslen(prefix);
	while(p_bytes < 2) {
		prefix[p_len++] = L'_';
		p_bytes++;
	}
	prefix[p_len] = L'\0';
	
	if(last_dot != NULL) {
		msdos_extract_oem_part(last_dot + 1, NULL, ext, 3, uCodePage);
	}
	if(ext[0] != L'\0') {
		_snwprintf(short_name, 13, L"%s%04X~1.%s", prefix, h16, ext);
	} else {
		_snwprintf(short_name, 13, L"%s%04X~1", prefix, h16);
	}
	short_name[12] = L'\0';
}

bool msdos_is_generated_8dot3_name(const wchar_t *name, UINT uCodePage)
{
	const wchar_t *dot = wcschr(name, L'.');
	size_t base_wlen = (dot != NULL) ? (size_t)(dot - name) : wcslen(name);
	
	if(dot != NULL) {
		if(wcschr(dot + 1, L'.') != NULL) {
			return false;
		}
		int ext_bytes = MyWideCharToMultiByte(uCodePage, 0, dot + 1, -1, NULL, 0, NULL, NULL) - 1;
		if(ext_bytes <= 0 || ext_bytes > 3) {
			return false;
		}
	}
	
	int base_bytes = MyWideCharToMultiByte(uCodePage, 0, name, (int)base_wlen, NULL, 0, NULL, NULL);
	if(base_bytes != 8 || base_wlen < 6) {
		return false;
	}
	if(name[base_wlen - 2] != L'~' || name[base_wlen - 1] != L'1') {
		return false;
	}
	for(size_t i = base_wlen - 6; i < base_wlen - 2; i++) {
		wchar_t c = name[i];
		if(!((c >= L'0' && c <= L'9') || (c >= L'A' && c <= L'F') || (c >= L'a' && c <= L'f'))) {
			return false;
		}
	}
	return true;
}

inline void msdos_append_wide_path(wchar_t *base, size_t max_len, const wchar_t *part)
{
	size_t len = wcslen(base);
	if(len == 0 || base[len - 1] == L'\\' || base[len - 1] == L'/' || (len == 2 && base[1] == L':')) {
		my_wcscat_s(base, max_len, part);
	} else {
		my_wcscat_s(base, max_len, L"\\");
		my_wcscat_s(base, max_len, part);
	}
}

bool msdos_resolve_single_level_8dot3(const wchar_t *dir_path, const wchar_t *target_name, wchar_t *resolved_name, size_t max_len, UINT uCodePage)
{
	wchar_t search_path[MAX_PATH];
	my_wcscpy_s(search_path, MAX_PATH, dir_path);
	msdos_append_wide_path(search_path, MAX_PATH, L"*");
	
	WIN32_FIND_DATAW fd = {0};
	HANDLE hFind = FindFirstFileW(search_path, &fd);
	bool found = false;
	
	if(hFind != INVALID_HANDLE_VALUE) {
		do {
			if(fd.cAlternateFileName[0] == L'\0' && !msdos_is_legal_8dot3_name(fd.cFileName, uCodePage)) {
				wchar_t gen_short[16];
				bool is_dir = ((fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0);
				msdos_generate_8dot3_name(fd.cFileName, gen_short, uCodePage, is_dir);
				if(_wcsicmp(gen_short, target_name) == 0) {
					my_wcscpy_s(resolved_name, max_len, fd.cFileName);
					found = true;
					break;
				}
			}
		} while(FindNextFileW(hFind, &fd));
		FindClose(hFind);
	}
	return found;
}

void msdos_resolve_generated_8dot3_path(const wchar_t *src_path, wchar_t *dst_path, size_t max_len, UINT uCodePage)
{
	if(wcsstr(src_path, L"~1") == NULL) {
		my_wcscpy_s(dst_path, max_len, src_path);
		return;
	}
	if(wcspbrk(src_path, L"*?") == NULL && GetFileAttributesW(src_path) != INVALID_FILE_ATTRIBUTES) {
		my_wcscpy_s(dst_path, max_len, src_path);
		return;
	}
	size_t src_len = wcslen(src_path);
	bool has_trailing_slash = (src_len > 0 && (src_path[src_len - 1] == L'\\' || src_path[src_len - 1] == L'/'));
	wchar_t temp[MAX_PATH];
	my_wcscpy_s(temp, MAX_PATH, src_path);
	
	wchar_t current[MAX_PATH] = {0};
	wchar_t *p = temp;
	
	if(p[0] != L'\0' && p[1] == L':') {
		current[0] = p[0];
		current[1] = L':';
		current[2] = L'\0';
		p += 2;
		if(*p == L'\\' || *p == L'/') {
			my_wcscat_s(current, MAX_PATH, L"\\");
			p++;
		}
	} else if((p[0] == L'\\' || p[0] == L'/') && (p[1] == L'\\' || p[1] == L'/')) {
		my_wcscpy_s(dst_path, max_len, src_path);
		return;
	} else if(*p == L'\\' || *p == L'/') {
		my_wcscpy_s(current, MAX_PATH, L"\\");
		p++;
	}
	while(*p != L'\0') {
		while(*p == L'\\' || *p == L'/') {
			p++;
		}
		if(*p == L'\0') {
			break;
		}
		wchar_t *next_sep = wcspbrk(p, L"\\/");
		if(next_sep != NULL) {
			*next_sep = L'\0';
		}
		wchar_t candidate[MAX_PATH];
		my_wcscpy_s(candidate, MAX_PATH, current);
		msdos_append_wide_path(candidate, MAX_PATH, p);
		
		if(msdos_is_generated_8dot3_name(p, uCodePage) && GetFileAttributesW(candidate) == INVALID_FILE_ATTRIBUTES) {
			wchar_t resolved[MAX_PATH];
			if(msdos_resolve_single_level_8dot3(current, p, resolved, MAX_PATH, uCodePage)) {
				msdos_append_wide_path(current, MAX_PATH, resolved);
			} else {
				my_wcscpy_s(current, MAX_PATH, candidate);
			}
		} else {
			my_wcscpy_s(current, MAX_PATH, candidate);
		}
		if(next_sep == NULL) {
			break;
		}
		p = next_sep + 1;
	}
	if(has_trailing_slash && current[0] != L'\0' && !my_wcstr_endswith(current, L'\\') && !my_wcstr_endswith(current, L'/')) {
		my_wcscat_s(current, MAX_PATH, L"\\");
	}
	my_wcscpy_s(dst_path, max_len, current);
}

inline bool msdos_need_to_resolve_path(LPCSTR lpFileName, UINT uCodePage)
{
#ifdef USE_ACTIVE_CP_TO_FILE_APIS
	if(uCodePage != uCodePageOEM) {
		return true;
	}
#endif
	return (lpFileName != NULL && my_strstr(lpFileName, "~1") != NULL);
}

inline void msdos_resolve_mb_path_to_wide(LPCSTR lpFileName, LPWSTR wcResolvedPath, size_t max_len, UINT uCodePage)
{
	wchar_t wcTemp[MAX_PATH];
	MultiByteToWideChar(uCodePage, 0, lpFileName, -1, wcTemp, MAX_PATH);
	msdos_resolve_generated_8dot3_path(wcTemp, wcResolvedPath, max_len, uCodePage);
}

const char *msdos_search_command_com(const char *command_path, const char *env_path)
{
	static char tmp[MAX_PATH];
	char path[MAX_PATH], *file_name;
	const char *sep = NULL;
	
	// check if COMMAND.COM is in the same directory as the target program file
	if(MyGetFullPathNameA(command_path, MAX_PATH, tmp, &file_name) != 0 && file_name != NULL) {
		*file_name = '\0';
		my_strcat_s(tmp, sizeof(tmp), "COMMAND.COM");
		if(my_access(tmp, 0) == 0) {
			return(tmp);
		}
	}
	
	// check if COMMAND.COM is in the same directory as the running msdos.exe
	if(MyGetModuleFileNameA(NULL, path, MAX_PATH) != 0 && MyGetFullPathNameA(path, MAX_PATH, tmp, &file_name) != 0 && file_name != NULL) {
		*file_name = '\0';
		my_strcat_s(tmp, sizeof(tmp), "COMMAND.COM");
		if(my_access(tmp, 0) == 0) {
			return(tmp);
		}
	}
	
	// check if COMMAND.COM is in the current directory
	if(MyGetFullPathNameA("COMMAND.COM", MAX_PATH, tmp, &file_name) != 0) {
		if(my_access(tmp, 0) == 0) {
			return(tmp);
		}
	}
	
	// cehck if COMMAND.COM is in the directory that is in MSDOS_PATH and PATH environment variables
	while(env_path != NULL && *env_path != '\0') {
		if((sep = my_strchr(env_path, ';')) != NULL) {
			int len = sep - env_path;
			memcpy(path, env_path, len);
			path[len] = '\0';
			env_path = sep + 1;
		} else {
			my_strcpy_s(path, sizeof(path), env_path);
			env_path += strlen(env_path);
		}
		if(path[0] != '\0' && path[0] != '%') {
			my_strcpy_s(tmp, sizeof(tmp), msdos_combine_path(path, "COMMAND.COM"));
			if(my_access(tmp, 0) == 0) {
				return(tmp);
			}
		}
	}
	return(NULL);
}

int msdos_drive_number(const char *path)
{
	const char *tmp = MyGetVolumePathNameA(path);
	
	if(strlen(tmp) >= 2 && tmp[1] == ':') {
		if(tmp[0] >= 'a' && tmp[0] <= 'z') {
			return(tmp[0] - 'a');
		} else if(tmp[0] >= 'A' && tmp[0] <= 'Z') {
			return(tmp[0] - 'A');
		}
	}
//	return(msdos_drive_number("."));
	return(_getdrive() - 1);
}

const char *msdos_volume_label(const char *path)
{
	static char tmp[MAX_PATH];
	
	if(!GetVolumeInformationA(MyGetVolumePathNameA(path), tmp, MAX_PATH, NULL, NULL, NULL, NULL, 0)) {
		memset(tmp, 0, sizeof(tmp));
	}
	return(tmp);
}

const char *msdos_short_volume_label(const char *label)
{
	static char tmp[(8 + 1 + 3) + 1];
	char *dst_n = tmp;
	char *dst_e = tmp + 9;
	char source[MAX_PATH];
	char *name = source, *ext;
	
	my_strcpy_s(source, sizeof(source), label);
	if((ext = my_strrchr(source, '.')) != NULL) {
		*ext++ = '\0';
	}
	my_strcpy_s(tmp, sizeof(tmp), "        .   ");
	
	for(int i = 0; i < 8 && *name != '\0'; i++) {
		if(msdos_lead_byte_check(*name)) {
			if(++i == 8 || *(name + 1) == '\0') {
				break;
			}
			*dst_n++ = *name++;
			*dst_n++ = *name++;
		} else {
			*dst_n++ = *name++;
		}
	}
	if(ext != NULL) {
		for(int i = 0; i < 3 && *ext != '\0'; i++) {
			if(msdos_lead_byte_check(*ext)) {
				if(++i == 3 || *(ext + 1) == '\0') {
					break;
				}
				*dst_e++ = *ext++;
				*dst_e++ = *ext++;
			} else {
				*dst_e++ = *ext++;
			}
		}
	}
	msdos_strupr(tmp);
	return(tmp);
}

static inline UINT16 msdos_error_code(unsigned long oserrno)
{
	switch(oserrno) {
	case ERROR_FILE_EXISTS:            // 80
	case ERROR_ALREADY_EXISTS:         // 183
		return ERROR_ACCESS_DENIED;
	}
	return (UINT16)oserrno;
}

int msdos_error_class(UINT16 code)
{
	switch(code) {
	case  4: // Too many open files
	case  8: // Insufficient memory
		return 1; // Out of resource
	case  5: // Access denied
		return 3; // Authorization
	case  7: // Memory control block destroyed
		return 4; // Internal
	case  2: // File not found
	case  3: // Path not found
	case 15: // Invaid drive specified
	case 18: // No more files
		return 8; // Not found
	case 32: // Sharing violation
	case 33: // Lock violation
		return 10; // Locked
//	case 16: // Removal of current directory attempted
	case 19: // Attempted write on protected disk
	case 21: // Drive not ready
//	case 29: // Write failure
//	case 30: // Read failure
//	case 82: // Cannot create subdirectory
		return 11; // Media
	case 80: // File already exists
		return 12; // Already exist
	default:
		return 13; // Unknown
	}
}

// A new DOS handle must fit the process's handle table: 20 entries (the
// PSP's), or the count set with int 21h AH=67h.  Real DOS fails the call with
// error 4 when it is full, and programs count their free handles that way:
// Borland's run-time (TASM, TLINK) opens NUL until that fails, storing each
// handle in a small array.  Device and write-mode opens were not limited, so
// such a loop ran past its array (and the stack) once a parent process held
// handles of its own, e.g. TASM or TLINK started by Micro-C's CC.
int msdos_fd_limit(int fd)
{
	if(fd != -1) {
		process_t *process = msdos_process_info_get(current_psp, false);
		if(fd >= (process ? process->max_files : max_files)) {
			_close(fd);
			fd = -1;
			_doserrno = ERROR_TOO_MANY_OPEN_FILES;
		}
	}
	return(fd);
}

int msdos_open(const char *path, int oflag, UINT8 dos_mode = 0x40)
{
#if 0
	if((oflag & (_O_RDONLY | _O_WRONLY | _O_RDWR)) != _O_RDONLY) {
		return(my_open(path, oflag));
	}
#endif
	DWORD access = 0;
	switch(oflag & (_O_RDONLY | _O_WRONLY | _O_RDWR)) {
	case _O_RDONLY:
		access = GENERIC_READ;
		break;
	case _O_WRONLY:
		access = GENERIC_WRITE;
		break;
	case _O_RDWR:
		access = GENERIC_READ | GENERIC_WRITE;
		break;
	default:
		access = GENERIC_READ;
		break;
	}
	
	DWORD share_mode = 0;
	switch(dos_mode & 0x70) {
	case 0x10:
		share_mode = 0;
		break;
	case 0x20:
		share_mode = FILE_SHARE_READ;
		break;
	case 0x30:
		share_mode = FILE_SHARE_WRITE;
		break;
	case 0x40:
	case 0x00:
	default:
		share_mode = FILE_SHARE_READ | FILE_SHARE_WRITE;
		break;
	}
	
	BOOL inherit = !(oflag & _O_NOINHERIT) && !(dos_mode & 0x80);
	SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, inherit };
	DWORD disposition;
	switch(oflag & (_O_CREAT | _O_EXCL | _O_TRUNC)) {
	default:
	case _O_EXCL:
		disposition = OPEN_EXISTING;
		break;
	case _O_CREAT:
		disposition = OPEN_ALWAYS;
		break;
	case _O_CREAT | _O_EXCL:
	case _O_CREAT | _O_TRUNC | _O_EXCL:
		disposition = CREATE_NEW;
		break;
	case _O_TRUNC:
	case _O_TRUNC | _O_EXCL:
		disposition = TRUNCATE_EXISTING;
		break;
	case _O_CREAT | _O_TRUNC:
		disposition = CREATE_ALWAYS;
		break;
	}
	
	HANDLE h = INVALID_HANDLE_VALUE;
	for(int retry = 0; retry <= sharing_retry_count; retry++) {
		h = MyCreateFileA(path, access, share_mode, &sa, disposition,
			FILE_ATTRIBUTE_NORMAL, NULL);
		if(h != INVALID_HANDLE_VALUE) {
			break;
		}
		DWORD err = GetLastError();
		if(err != ERROR_SHARING_VIOLATION && err != ERROR_LOCK_VIOLATION) {
			break;
		}
		if(retry < sharing_retry_count) {
			Sleep((DWORD)sharing_retry_delay * 55);
		}
	}
	if(h == INVALID_HANDLE_VALUE) {
		_doserrno = msdos_error_code(GetLastError());
		return(-1);
	}
	
	int fd = _open_osfhandle((intptr_t) h, oflag);
	if(fd >= max_files) {
		_close(fd);
		fd = -1;
		_doserrno = ERROR_TOO_MANY_OPEN_FILES;
	} else if(fd == -1) {
		CloseHandle(h);
	}
	return(fd);
}

int msdos_open_device(const char *path, int oflag, int *sio_port, int *lpt_port)
{
	int fd = -1;
	
	*sio_port = *lpt_port = 0;
	
	if(!strnicmp(path, "\\DEV\\", 5)) {
		path += 5;
	}
	if(msdos_is_con_path(path)) {
		// MODE.COM opens CON device with read/write mode :-(
		if((oflag & (_O_RDONLY | _O_WRONLY | _O_RDWR)) == _O_RDWR) {
			oflag &= ~(_O_RDONLY | _O_WRONLY | _O_RDWR);
			oflag |= _O_RDONLY;
		}
		if((fd = msdos_open("CON", oflag)) == -1) {
//			fd = msdos_open("NUL", oflag);
		}
	} else if((*sio_port = msdos_is_comm_path(path)) != 0) {
		fd = msdos_open("NUL", oflag);
		msdos_set_comm_params(*sio_port, path);
	} else if((*lpt_port = msdos_is_prn_path(path)) != 0) {
		fd = msdos_open("NUL", oflag);
	} else if(dos_get_device(path).dw) {
		// create a temporary file to get a valid file descriptor for the device
//		fd = my_open(path, _O_CREAT | _O_TEMPORARY, _S_IREAD | _S_IWRITE);
		char temp_dir[MAX_PATH], temp_file[MAX_PATH];
		if(GetTempPathA(MAX_PATH, temp_dir) != 0 && GetTempFileNameA(temp_dir, "DEV", 0, temp_file) != 0) {
			fd = my_open(temp_file, _O_CREAT | _O_RDWR | _O_BINARY | _O_TEMPORARY, _S_IREAD | _S_IWRITE);
		} else {
			fd = msdos_open("NUL", oflag);
		}
	} else if(msdos_is_device_path(path)) {
		fd = msdos_open("NUL", oflag);
//	} else if(oflag & _O_CREAT) {
//		fd = my_open(path, oflag, _S_IREAD | _S_IWRITE);
//	} else {
//		fd = my_open(path, oflag);
	}
	return(fd);
}

UINT16 msdos_device_info(const char *path)
{
	PAIR32 device;
	device_t *device_header;
	
	if(!strnicmp(path, "\\DEV\\", 5)) {
		path += 5;
	}
	if(msdos_is_con_path(path)) {
		return(0x80d3);
	} else if(msdos_is_comm_path(path)) {
		return(0x80a0);
	} else if(msdos_is_prn_path(path)) {
//		return(0xa8c0);
		return(0x80a0);
	} else if(msdos_is_device_path(path)) {
		if(my_strstr(path, "EMMXXXX0") != NULL && support_ems) {
			return(0xc0c0);
		}
//		if(my_strstr(path, "MSCD001") != NULL) {
//			return(0xc880);
//		}
		if(my_strstr(path, "$IBMAFNT") != NULL ||
		   my_strstr(path, "$IBMADSP") != NULL ||
		   my_strstr(path, "$IBMAIAS") != NULL ||
		   my_strstr(path, "FP$ATOK6") != NULL) {
//			return(0xc080);
			return(0x0080);
		}
		// search in the device_t linked list
		device = dos_get_device(path);
		if(device.dw){
			device_header = (device_t*)FAR_POINTER(device);
			return(device_header->attributes);
		}
		return(0x8084);
	} else {
		return(msdos_drive_number(path));
	}
}

void msdos_ensure_file_id(int fd)
{
	if(!file_handler[fd].file_id_checked) {
		file_handler[fd].file_id_checked = true;
		file_handler[fd].has_file_id = false;
		
		if(!file_handler[fd].atty && !(file_handler[fd].info & 0x8000)) {
			HANDLE hFile = (HANDLE)_get_osfhandle(fd);
			BY_HANDLE_FILE_INFORMATION bhfi;
			
			if(hFile != INVALID_HANDLE_VALUE && GetFileInformationByHandle(hFile, &bhfi)) {
				if(bhfi.nFileIndexHigh != 0 || bhfi.nFileIndexLow != 0) {
					file_handler[fd].has_file_id = true;
					file_handler[fd].volume_serial = bhfi.dwVolumeSerialNumber;
					file_handler[fd].file_index_high = bhfi.nFileIndexHigh;
					file_handler[fd].file_index_low = bhfi.nFileIndexLow;
				}
			}
		}
	}
}

bool msdos_file_lock_overlapped(int fd, DWORD offset, DWORD length)
{
	if(length == 0) {
		return false;
	}
	UINT64 start1 = (UINT64)offset;
	UINT64 end1 = start1 + (UINT64)length - 1;
	const char *target_path = file_handler[fd].path;
	char target_short_path[MAX_PATH] = {0};
	
	for(int i = 0; i < MAX_FILE_LOCKS; i++) {
		if(file_locks[i].used && file_locks[i].length > 0) {
			int lock_fd = file_locks[i].fd;
			bool same_file = (lock_fd == fd);
			
			if(!same_file && lock_fd >= 0 && lock_fd < MAX_FILES && file_handler[lock_fd].valid) {
				msdos_ensure_file_id(fd);
				msdos_ensure_file_id(lock_fd);
				
				if(file_handler[fd].has_file_id && file_handler[lock_fd].has_file_id) {
					if(file_handler[fd].volume_serial == file_handler[lock_fd].volume_serial &&
					   file_handler[fd].file_index_high == file_handler[lock_fd].file_index_high &&
					   file_handler[fd].file_index_low == file_handler[lock_fd].file_index_low) {
						same_file = true;
					}
				} else if(target_path[0] != '\0' && file_handler[lock_fd].path[0] != '\0') {
					if(_stricmp(file_handler[lock_fd].path, target_path) == 0) {
						same_file = true;
					} else {
						if(target_short_path[0] == '\0') {
							my_strcpy_s(target_short_path, sizeof(target_short_path), msdos_short_path(target_path));
						}
						if(_stricmp(msdos_short_path(file_handler[lock_fd].path), target_short_path) == 0) {
							same_file = true;
						}
					}
				}
			}
			if(same_file) {
				UINT64 start2 = (UINT64)file_locks[i].offset;
				UINT64 end2 = start2 + (UINT64)file_locks[i].length - 1;
				if(start1 <= end2 && start2 <= end1) {
					return true;
				}
			}
		}
	}
	return false;
}

bool msdos_file_locked(int fd, unsigned int count)
{
	if(count == 0) {
		return true;
	}
	if(!(fd >= 0 && fd < MAX_FILES && file_handler[fd].valid && !file_handler[fd].atty && !(file_handler[fd].info & 0x8000))) {
		return true;
	}
	long pos = _tell(fd);
	if(pos < 0) {
		return true;
	}
	for(int retry = 0; retry <= sharing_retry_count; retry++) {
		if(!msdos_file_lock_overlapped(fd, (DWORD)pos, (DWORD)count)) {
			return true;
		}
		if(retry < sharing_retry_count) {
			Sleep((DWORD)sharing_retry_delay * 55);
		}
	}
	_doserrno = ERROR_LOCK_VIOLATION; // 0x21 (33)
	return false;
}

bool msdos_file_lock_add(int fd, UINT16 psp, DWORD offset, DWORD length)
{
	for(int i = 0; i < MAX_FILE_LOCKS; i++) {
		if(!file_locks[i].used) {
			file_locks[i].used   = true;
			file_locks[i].fd     = fd;
			file_locks[i].psp    = psp;
			file_locks[i].offset = offset;
			file_locks[i].length = length;
			return true;
		}
	}
	return false;
}

int msdos_file_lock_find(int fd, UINT16 psp, DWORD offset, DWORD length)
{
	for(int i = 0; i < MAX_FILE_LOCKS; i++) {
		if(file_locks[i].used && file_locks[i].fd == fd && file_locks[i].psp == psp &&
		   file_locks[i].offset == offset && file_locks[i].length == length) {
			return i;
		}
	}
	return -1;
}

void msdos_file_handler_open(int fd, const char *path, int atty, int mode, UINT16 info, UINT16 psp_seg, int sio_port = 0, int lpt_port = 0)
{
	static int id = 0;
	char full[MAX_PATH], *name;
	
	if(MyGetFullPathNameA(path, MAX_PATH, full, &name) != 0 && !(info & DOS_DEVATTR_IOCTL)) {
		my_strcpy_s(file_handler[fd].path, sizeof(file_handler[fd].path), full);
	} else {
		my_strcpy_s(file_handler[fd].path, sizeof(file_handler[fd].path), path);
	}
	// isatty makes no distinction between CON & NUL
	// GetFileSize fails on CON, succeeds on NUL
	if(atty && (info != 0x80d3 || GetFileSize((HANDLE)_get_osfhandle(fd), NULL) == 0)) {
		if(info == 0x80d3) {
			info = 0x8084;
		}
		atty = 0;
	} else if(!atty && info == 0x80d3) {
//		info = msdos_drive_number(".");
		info = msdos_drive_number(path);
	}
	file_handler[fd].valid = 1;
	file_handler[fd].id = id++;	// dummy id for int 21h ax=71a6h
	file_handler[fd].atty = (sio_port == 0 && lpt_port == 0) ? atty : 0;
	file_handler[fd].mode = mode;
	file_handler[fd].info = info;
	file_handler[fd].psp = psp_seg;
	file_handler[fd].sio_port = sio_port;
	file_handler[fd].lpt_port = lpt_port;
	file_handler[fd].file_id_checked = false;
	
	// init system file table
	sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
	
	memset(sft, 0, sizeof(sft_t));
	
	sft->ref_count = 1;
	sft->open_mode = file_handler[fd].mode;
	sft->attrib = MyGetFileAttributesA(file_handler[fd].path) & 0xff;
	sft->dev_info = file_handler[fd].info & 0xff;
	if(sft->open_mode & 0x80) {
		sft->dev_info |= 0x1000;
	}
	if(!(file_handler[fd].info & 0x80)) {
		sft->dev_driver.w.l = sizeof(dpb_t) * (file_handler[fd].info & 0x1f);
		sft->dev_driver.w.h = DPB_TOP >> 4;
		
		FILETIME time, local;
		HANDLE hHandle;
		WORD dos_date = 0, dos_time = 0;
		DWORD file_size = 0;
		if((hHandle = (HANDLE)_get_osfhandle(fd)) != INVALID_HANDLE_VALUE) {
			if(GetFileTime(hHandle, NULL, NULL, &time)) {
				FileTimeToLocalFileTime(&time, &local);
				FileTimeToDosDateTime(&local, &dos_date, &dos_time);
			}
			file_size = GetFileSize(hHandle, NULL);
		}
		sft->file_time = dos_time;
		sft->file_date = dos_date;
		sft->file_size = file_size;
	}
	
	char fname[MAX_PATH] = {0}, ext[MAX_PATH] = {0};
	_splitpath(file_handler[fd].path, NULL, NULL, fname, ext);
	msdos_strupr(fname);
	msdos_strupr(ext);
	memset(&sft->file_name[0], 0x20, 11);
	memcpy(&sft->file_name[0], fname, min(strlen(fname), 8));
	if(ext[0] == '.') {
		memcpy(&sft->file_name[8], ext + 1, min(strlen(ext + 1), 3));
	} else if(ext[0] != '\0') {
		memcpy(&sft->file_name[8], ext, min(strlen(ext), 3)); // just in case...
	}
	sft->owner_psp = psp_seg;
}

void msdos_file_handler_dup(int dst, int src, UINT16 psp_seg)
{
	my_strcpy_s(file_handler[dst].path, sizeof(file_handler[dst].path), file_handler[src].path);
	file_handler[dst].valid = 1;
	file_handler[dst].id = file_handler[src].id;
	file_handler[dst].atty = file_handler[src].atty;
	file_handler[dst].mode = file_handler[src].mode;
	file_handler[dst].info = file_handler[src].info;
	file_handler[dst].psp = psp_seg;
	file_handler[dst].sio_port = file_handler[src].sio_port;
	file_handler[dst].lpt_port = file_handler[src].lpt_port;
	file_handler[dst].file_id_checked = file_handler[src].file_id_checked;
	file_handler[dst].has_file_id = file_handler[src].has_file_id;
	file_handler[dst].volume_serial = file_handler[src].volume_serial;
	file_handler[dst].file_index_high = file_handler[src].file_index_high;
	file_handler[dst].file_index_low = file_handler[src].file_index_low;
	
	sft_t *sft_src = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * src);
	sft_t *sft_dst = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * dst);
	sft_src->ref_count++;
	memcpy(sft_dst, sft_src, sizeof(sft_t));
	sft_dst->ref_count = sft_src->ref_count;
}

int msdos_file_handler_close(int fd)
{
#if 0
	// don't close the standard streams even if a program wants to
	if((fd > 2) || (file_handler[fd].valid > 1))
#else
	if(file_handler[fd].valid > 0)
#endif 
	{
		file_handler[fd].valid--;
	}
	if(!file_handler[fd].valid) {
		HANDLE hFile = (HANDLE)_get_osfhandle(fd);
		for(int i = 0; i < MAX_FILE_LOCKS; i++) {
			if(file_locks[i].used && file_locks[i].fd == fd) {
				if(hFile != INVALID_HANDLE_VALUE) {
					UnlockFile(hFile, file_locks[i].offset, 0, file_locks[i].length, 0);
				}
				file_locks[i].used = false;
			}
		}
		sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
		memset(sft, 0, sizeof(sft_t));
	}
	return file_handler[fd].valid;
}

inline int msdos_file_attribute_create(UINT16 new_attr)
{
	return(new_attr & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN |
	                   FILE_ATTRIBUTE_SYSTEM | FILE_ATTRIBUTE_ARCHIVE |
	                   FILE_ATTRIBUTE_DIRECTORY));
}

// find file

int msdos_find_file_check_attribute(int attribute, int allowed_mask, int required_mask)
{
	if((allowed_mask & 0x08) && !(attribute & FILE_ATTRIBUTE_DIRECTORY)) {
		return(0);	// search directory only !!!
	} else if(!(allowed_mask & 0x02) && (attribute & FILE_ATTRIBUTE_HIDDEN)) {
		return(0);
	} else if(!(allowed_mask & 0x04) && (attribute & FILE_ATTRIBUTE_SYSTEM)) {
		return(0);
	} else if(!(allowed_mask & 0x10) && (attribute & FILE_ATTRIBUTE_DIRECTORY)) {
		return(0);
	} else if((attribute & required_mask) != required_mask) {
		return(0);
	} else {
		return(1);
	}
}

int msdos_find_file_has_8dot3name(WIN32_FIND_DATAA *fd)
{
#ifndef USE_ACTIVE_CP_TO_FILE_APIS
	if(fd->cAlternateFileName[0]) {
		return(1);
	}
	if(strcmp(fd->cFileName, ".") == 0 || strcmp(fd->cFileName, "..") == 0) {
		return(1);
	}
	size_t len = strlen(fd->cFileName);
	if(len > 12) {
		return(0);
	}
	const char *ext = my_strrchr(fd->cFileName, '.');
	if((ext ? ext - fd->cFileName : len) > 8) {
		return(0);
	}
	if(ext && strlen(ext) > 4) {
		return(0);
	}
	if(ext && ext != my_strchr(fd->cFileName, '.')) {
		return(0);
	}
	if(my_strchr(fd->cFileName, ' ') != NULL) {
		return(0);
	}
#endif
	return(1);
}

void msdos_find_file_conv_local_time(WIN32_FIND_DATAA *fd)
{
	FILETIME local;
	
	FileTimeToLocalFileTime(&fd->ftCreationTime, &local);
	fd->ftCreationTime.dwLowDateTime = local.dwLowDateTime;
	fd->ftCreationTime.dwHighDateTime = local.dwHighDateTime;
	
	FileTimeToLocalFileTime(&fd->ftLastAccessTime, &local);
	fd->ftLastAccessTime.dwLowDateTime = local.dwLowDateTime;
	fd->ftLastAccessTime.dwHighDateTime = local.dwHighDateTime;
	
	FileTimeToLocalFileTime(&fd->ftLastWriteTime, &local);
	fd->ftLastWriteTime.dwLowDateTime = local.dwLowDateTime;
	fd->ftLastWriteTime.dwHighDateTime = local.dwHighDateTime;
}

// i/o

void msdos_stdio_reopen()
{
	if(!file_handler[0].valid) {
		int res = _dup2(DUP_STDIN, 0);
		msdos_file_handler_open(0, "STDIN", _isatty(0), 0, 0x80d3, 0);
	}
	if(!file_handler[1].valid) {
		int res = _dup2(DUP_STDOUT, 1);
		msdos_file_handler_open(1, "STDOUT", _isatty(1), 1, 0x80d3, 0);
	}
	if(!file_handler[2].valid) {
		int res = _dup2(DUP_STDERR, 2);
		msdos_file_handler_open(2, "STDERR", _isatty(2), 1, 0x80d3, 0);
	}
	if(!file_handler[3].valid) {
		int res = _dup2(DUP_STDAUX, 3);
		msdos_file_handler_open(3, "STDAUX", 0, 2, 0x80c0, 0);
	}
	if(!file_handler[4].valid) {
		int res = _dup2(DUP_STDPRN, 4);
//		msdos_file_handler_open(4, "STDPRN", 0, 1, 0xa8c0, 0, 0, 1); // LPT1
		msdos_file_handler_open(4, "STDPRN", 0, 1, 0x80a0, 0, 0, 1); // LPT1
	}
	for(int i = 0; i < 5; i++) {
		if(msdos_psp_get_file_table(i, current_psp) == 0xff) {
			msdos_psp_set_file_table(i, i, current_psp);
		}
	}
}

int msdos_read(process_t *process, int fd, void *buffer, unsigned int count)
{
	if(fd < process->max_files && file_handler[fd].valid && file_handler[fd].sio_port >= 1 && file_handler[fd].sio_port <= 4) {
		// read from serial port
		int read = 0;
		if(sio_port_number[file_handler[fd].sio_port - 1] != 0) {
			UINT8 *buf = (UINT8 *)buffer;
			UINT8 modem_ctrl = sio_read(file_handler[fd].sio_port - 1, 4);
			UINT8 selector = sio_read(file_handler[fd].sio_port - 1, 3);
			if((modem_ctrl & 0x03) != 0x01) {
				sio_write(file_handler[fd].sio_port - 1, 4, (modem_ctrl & ~0x03) | 0x01);
			}
			sio_write(file_handler[fd].sio_port - 1, 3, selector & ~0x80);
			DWORD timeout = timeGetTime() + 1000;
			while(read < count) {
				if(sio_read(file_handler[fd].sio_port - 1, 5) & 0x01) {
					buf[read++] = sio_read(file_handler[fd].sio_port - 1, 0);
					timeout = timeGetTime() + 1000;
				} else {
					if(timeGetTime() > timeout) {
						break;
					}
					Sleep(10);
				}
			}
			sio_write(file_handler[fd].sio_port - 1, 3, selector);
		}
		return(read);
	}
	if(!msdos_file_locked(fd, count)) {
		return(-1);
	}
	return(_read(fd, buffer, count));
}

int console_kbhit()
{
	if(!pcbios_is_key_buffer_empty()) {
		return(1);
	}
	if(kbc_buffer == NULL) {
		return(0);
	}
	update_console_input();
	// if we are in vm86 mode, this probably won't work
	enter_key_buf_lock();
	if(kbc_buffer->empty()) {
		leave_key_buf_lock();
		return(0);
	}
	if(!(kbd_status & 1) && key_port_read && key_port_has_key) {
		kbc_buffer->read();
		if(kbc_buffer->empty()) {
			leave_key_buf_lock();
			return(0);
		}
	}
	if(*(UINT16 *)(mem + 4 * 9 + 0) == (IRET_SIZE + 5 * 9) &&
	   *(UINT16 *)(mem + 4 * 9 + 2) == (IRET_TOP >> 4)) {
		int ret = 0;
		while(!kbc_buffer->empty()) {
			int key_data = kbc_buffer->read();
			if(!((key_data >> 16) & 0x80)) {
				pcbios_set_key_buffer((UINT8)(key_data & 0xff), (UINT8)((key_data >> 8) & 0xff));
				ret = 1;
				break;
			}
		}
		leave_key_buf_lock();
		return(ret);
	}
	if(!CPU_I_FLAG || (pic[0].imr & 2) || (pic[0].isr & 2)) {
		leave_key_buf_lock();
		return(0);  // can't do an irq with I flag clear or irq 1 disabled or irq 1 in service
	}
	// fake a kbd irq without calling pic_req, if that causes problems
	// then we need to make sure irq 1 is set in service and not irq 0
	while(!msdos_exit && pcbios_is_key_buffer_empty() && !kbc_buffer->empty()) {
		int key_data = kbc_buffer->read_not_remove(0);
		kbd_data = (UINT8)((key_data >> 16) & 0xff);
		key_port_has_key = true;
		key_port_read = false;
		kbd_status |= 1;
		UINT16 tmp_cs = CPU_CS;
		UINT32 tmp_eip = CPU_EIP;
		UINT32 tmp_sp = CPU_SP;  // save sp in case CS:EIP is reached while in the int 9 handler

		CPU_PUSHF();
		CPU_CALL_FAR(*(UINT16 *)(mem + 4 * 9 + 2), *(UINT16 *)(mem + 4 * 9 + 0));
		CPU_SET_I_FLAG(0);
		while(!msdos_exit && !(tmp_cs == CPU_CS && tmp_eip == CPU_EIP && tmp_sp == CPU_SP)) {
			try {
				hardware_run_cpu();
			} catch(...) {
			}
		}
		// if the int 9 handler isn't reading the key then bail
		// as it will loop infinitely, this should never happen
		if(kbd_status & 1) {
			break;
		}
		// if the bios int 9 handler isn't called, remove the stale key
		// hopefully the new handler will fill the key buffer
		if(key_port_read) {
			kbc_buffer->read();
		}
	}
	leave_key_buf_lock();
	if(!pcbios_is_key_buffer_empty()) {
		return(1);
	}
	return(0);
}

int msdos_kbhit()
{
	msdos_stdio_reopen();
	int val = 0;
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(0, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
		// stdin is redirected to file
		return(eof(fd) == 0);
	}
	
	// check keyboard status
	if(!pcbios_is_key_buffer_empty()) {
		return(1);
	}
	try {
		val = console_kbhit();
	} catch(...) {
	}
	return(val);
}

bool msdos_check_ctrl_break()
{
	bool key_not_empty = false;
	
	if(ctrl_break_pressed) {
		ctrl_break_detected = true;
		ctrl_break_pressed = false;
	}
	if(ctrl_c_pressed) {
		ctrl_c_detected = true;
		ctrl_c_pressed = false;
	}
	if(ctrl_break_detected || ctrl_c_detected) {
		return true;
	}
	if(!pcbios_is_key_buffer_empty()) {
		key_not_empty = true;
	} else {
		process_t *process = msdos_process_info_get(current_psp);
		int fd = msdos_psp_get_file_table(0, current_psp);
		if(fd < process->max_files && file_handler[fd].valid && file_handler[fd].atty) {
			try {
				if(console_kbhit()) {
					key_not_empty = true;
				}
			} catch(...) {
			}
		}
	}
	if(key_not_empty) {
		UINT8 key_char = 0, key_scan = 0;
		if(pcbios_check_key_buffer(&key_char, &key_scan)) {
			if(key_char == 0x03) {
				pcbios_get_key_buffer(&key_char, &key_scan);
				ctrl_c_detected = true;
				return true;
			} else if(key_char == 0x00 && key_scan == 0x00) {
				pcbios_get_key_buffer(&key_char, &key_scan);
				ctrl_break_detected = true;
				return true;
			}
		}
	}
	return false;
}

int msdos_getch_ex(int echo, unsigned int_num, UINT8 reg_ah)
{
	static char prev = 0;
	static char enhsc = 0;
	
	if(cpr_pos != -1) {
		char ret = cpr_buf[cpr_pos++];
		if(ret) {
			return(ret);
		}
		cpr_pos = -1;
	}
	
	msdos_stdio_reopen();
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(0, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
		// stdin is redirected to file
retry:
		char data;
		if(msdos_read(process, fd, &data, 1) == 1) {
			char tmp = data;
			if(data == 0x0a) {
				if(prev == 0x0d) {
					goto retry; // CRLF -> skip LF
				} else {
					data = 0x0d; // LF only -> CR
				}
			}
			prev = tmp;
			return(data);
		}
		return(EOF);
	}
	
	UINT8 key_char = 0, key_scan = 0;
	if(enhsc) {
		key_char = enhsc;
		enhsc = 0;
		return(key_char);
	}
	// input from console
	while(kbc_buffer != NULL && !msdos_exit) {
		if(!pcbios_is_key_buffer_empty()) {
			break;
		}
		if(!(fd < process->max_files && file_handler[fd].valid && file_handler[fd].atty && file_mode[file_handler[fd].mode].in)) {
			// NOTE: stdin is redirected to stderr when we do "type (file) | more" on freedos's command.com
			if(!console_kbhit()) {
				InputSleep(10);
			}
		} else {
			if(!update_key_buffer()) {
				InputSleep(10);
			}
		}
	}
	if(msdos_exit) {
		// insert CR to terminate input loops
		key_char = 0x0d;
		key_scan = 0;
	} else {
		pcbios_get_key_buffer(&key_char, &key_scan);
		if(!key_char || (key_char == 0xe0)) {
			enhsc = key_scan;
			key_char = 0;
		}
	}
	if(!msdos_exit && int_num == 0x21 && !(reg_ah == 0x06 || reg_ah == 0x07)) {
		if(key_char == 0x03) {
			ctrl_c_pressed = true;
		} else if(key_char == 0x00 && key_scan == 0x00) {
			ctrl_break_pressed = true;
		}
	}
	if(echo && key_char) {
		msdos_putch(key_char, int_num, reg_ah);
	}
	return(key_char);
}

inline int msdos_getch(unsigned int_num, UINT8 reg_ah)
{
	return(msdos_getch_ex(0, int_num, reg_ah));
}

inline int msdos_getche(unsigned int_num, UINT8 reg_ah)
{
	return(msdos_getch_ex(1, int_num, reg_ah));
}

int msdos_write(int fd, const void *buffer, unsigned int count)
{
	process_t *process = msdos_process_info_get(current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid && file_handler[fd].sio_port >= 1 && file_handler[fd].sio_port <= 4) {
		// write to serial port
		int written = 0;
		if(sio_port_number[file_handler[fd].sio_port - 1] != 0) {
			UINT8 *buf = (UINT8 *)buffer;
			UINT8 modem_ctrl = sio_read(file_handler[fd].sio_port - 1, 4);
			UINT8 selector = sio_read(file_handler[fd].sio_port - 1, 3);
			if((modem_ctrl & 0x03) != 0x03) {
				sio_write(file_handler[fd].sio_port - 1, 4, modem_ctrl | 0x03);
			}
			sio_write(file_handler[fd].sio_port - 1, 3, selector & ~0x80);
			DWORD timeout = timeGetTime() + 1000;
			while(written < count) {
				if(sio_read(file_handler[fd].sio_port - 1, 5) & 0x20) {
					sio_write(file_handler[fd].sio_port - 1, 0, buf[written++]);
					timeout = timeGetTime() + 1000;
				} else {
					if(timeGetTime() > timeout) {
						break;
					}
					Sleep(10);
				}
			}
			sio_write(file_handler[fd].sio_port - 1, 3, selector);
		}
		return(written);
	} else if(fd < process->max_files && file_handler[fd].valid && file_handler[fd].lpt_port >= 1 && file_handler[fd].lpt_port <= 3) {
		// write to printer port
		UINT8 *buf = (UINT8 *)buffer;
#ifdef SUPPORT_NP21W_PRINTER
		static DWORD prev_time = 0;
		static bool prev_conv_mode = true;
		static bool prev_jis_mode = false;
		static UINT8 prev_sjis_hi = 0;
		static UINT32 prev_esc_len = 0;
		static UINT8 prev_esc_buf[8] = {0};
		DWORD cur_time = timeGetTime();
		bool conv_mode = false;
		bool jis_mode = false;
		UINT8 sjis_hi = 0;
		UINT32 esc_len = 0;
		UINT8 esc_buf[8] = {0};
		
		if(file_handler[fd].lpt_port == 1) {
			conv_mode = pio[0].conv_mode;
			jis_mode = pio[0].jis_mode;
			sjis_hi = pio[0].sjis_hi;
			esc_len = pio[0].esc_len;
			memcpy(esc_buf, pio[0].esc_buf, 8);
			
			if(printer_type != PRINTER_NONE && get_output_code_page() == 932) {
				// enable sjis to jis conversion
				if(prev_time == 0) {
					prev_time = cur_time;
				}
				if(cur_time - prev_time >= 1000) {
					prev_conv_mode = true;
					prev_jis_mode = false;
					prev_sjis_hi = 0;
					prev_esc_len = 0;
					memset(prev_esc_buf, 0, 8);
				}
				pio[0].conv_mode = prev_conv_mode;
				pio[0].jis_mode = prev_jis_mode;
				pio[0].sjis_hi = prev_sjis_hi;
				pio[0].esc_len = prev_esc_len;
				memcpy(pio[0].esc_buf, prev_esc_buf, 8);
			}
		}
#endif
		for(unsigned int i = 0; i < count; i++) {
//			printer_out(file_handler[fd].lpt_port - 1, buf[i]);
			pcbios_printer_out(file_handler[fd].lpt_port - 1, buf[i]);
		}
#ifdef SUPPORT_NP21W_PRINTER
		if(file_handler[fd].lpt_port == 1) {
			prev_conv_mode = pio[0].conv_mode;
			prev_jis_mode = pio[0].jis_mode;
			prev_sjis_hi = pio[0].sjis_hi;
			prev_esc_len = pio[0].esc_len;
			memcpy(prev_esc_buf, pio[0].esc_buf, 8);
			prev_time = timeGetTime();
			
			pio[0].conv_mode = conv_mode;
			pio[0].jis_mode = jis_mode;
			pio[0].sjis_hi = sjis_hi;
			pio[0].esc_len = esc_len;
			memcpy(pio[0].esc_buf, esc_buf, 8);
		}
#endif
		return(count);
	} else if(fd == 1 && file_handler[1].valid && !file_handler[1].atty) {
		// CR+LF -> LF
		static int is_cr = 0;
		UINT8 *buf = (UINT8 *)buffer;
		for(unsigned int i = 0; i < count; i++) {
			UINT8 data = buf[i];
			if(is_cr) {
				if(data != 0x0a) {
					UINT8 tmp = 0x0d;
					_write(1, &tmp, 1);
				}
				_write(1, &data, 1);
				is_cr = 0;
			} else if(data == 0x0d) {
				is_cr = 1;
			} else {
				_write(1, &data, 1);
			}
		}
		return(count);
	}
	if(use_vram_thread) {
		vram_flush();
	}
	if(!msdos_file_locked(fd, count)) {
		return(-1);
	}
	return(_write(fd, buffer, count));
}

void msdos_putch(UINT8 data, unsigned int_num, UINT8 reg_ah)
{
	msdos_stdio_reopen();
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(1, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
		// stdout is redirected to file
		msdos_write(fd, &data, 1);
		return;
	}
	
	msdos_putch_noredir(data, int_num, reg_ah);
}

void msdos_putch_noredir(UINT8 data, unsigned int_num, UINT8 reg_ah)
{
	bool skip_int29h = false;
	
	// call int 29h ?
	if(*(UINT16 *)(mem + 4 * 0x29 + 0) == (IRET_SIZE + 5 * 0x29) &&
	   *(UINT16 *)(mem + 4 * 0x29 + 2) == (IRET_TOP >> 4)) {
		// int 29h is not hooked, no need to call int 29h
		skip_int29h = true;
	} else if(use_service_thread && in_service && main_thread_id != GetCurrentThreadId()) {
		// XXX: in usually we should not reach here
		// this is called from service thread to echo the input
		// we can not call int 29h because it causes a critial issue to control cpu running in main thread :-(
		skip_int29h = true;
	} else if(in_service_29h) {
		// disallow reentering call int 29h routine to prevent an infinite loop :-(
		skip_int29h = true;
	} else if(ansi_sys) {
		// ANSI.SYS does not seem to call int 29h for bell code
		if(is_kanji) {
			// kanji character
		} else if(is_esc) {
			// escape sequense
		} else {
			if(msdos_lead_byte_check(data)) {
				// lead byte of kanji character
			} else if(data == 0x1b) {
				// start escape sequence
			} else if(data == 0x07) {
				// bell
				skip_int29h = true;
			}
		}
	}
	if(skip_int29h) {
		msdos_putch_fast(data, int_num, reg_ah);
	} else {
		// this is called from main thread, so we can call int 29h :-)
		in_service_29h = true;
		try {
			UINT16 tmp_cs = CPU_CS;
			UINT32 tmp_eip = CPU_EIP;
			UINT16 tmp_ax = CPU_AX;
			UINT32 tmp_bx = CPU_BX; // BX may be destroyed by some versions of DOS 3.3
			
			// call int 29h routine is at DUMMY_TOP + DUMMY_INT_29H
			CPU_CALL_FAR(DUMMY_TOP >> 4, DUMMY_INT_29H);
			CPU_AL = data;
			src_int_num = int_num;
			
			// run cpu until call int 29h routine is done
			while(!msdos_exit && !(tmp_cs == CPU_CS && tmp_eip == CPU_EIP)) {
				try {
					hardware_run_cpu();
				} catch(...) {
				}
			}
			CPU_AX = tmp_ax;
			CPU_BX = tmp_bx;
		} catch(...) {
		}
		in_service_29h = false;
	}
}

void msdos_putch_fast(UINT8 data, unsigned int_num, UINT8 reg_ah)
{
	enter_putch_lock();
	msdos_putch_tmp(data, int_num, reg_ah);
	leave_putch_lock();
}

void msdos_putch_tmp(UINT8 data, unsigned int_num, UINT8 reg_ah)
{
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	SMALL_RECT rect;
	COORD co;
	static int p = 0;
//	static int is_kanji = 0;
//	static int is_esc = 0;
	static int stored_x;
	static int stored_y;
	static WORD stored_a;
	static char tmp[256], out[256];
	
	// output to console
	tmp[p++] = data;
	
	if(use_vram_thread) {
		vram_flush();
	}
	if(is_kanji) {
		// kanji character
		is_kanji = 0;
	} else if(is_esc) {
		// escape sequense
		if(use_vt) {
			if((data >= 'a' && data <= 'z') || (data >= 'A' && data <= 'Z')) {
				WriteConsoleA(hConOut, tmp, p, NULL, NULL);
				p = is_esc = 0;
			}
			return;
		} else if((tmp[1] == ')' || tmp[1] == '(') && p == 3) {
			p = is_esc = 0;
		} else if(tmp[1] == '=' && p == 4) {
			co.X = tmp[3] - 0x20;
			co.Y = tmp[2] - 0x20 + scr_top;
			SetConsoleCursorPosition(hConOut, co);
			mem[0x450 + mem[0x462] * 2] = co.X;
			mem[0x451 + mem[0x462] * 2] = co.Y - scr_top;
			cursor_moved = false;
			cursor_moved_by_crtc = false;
			p = is_esc = 0;
		} else if((data >= 'a' && data <= 'z') || (data >= 'A' && data <= 'Z') || data == '*') {
			if(cursor_moved_by_crtc) {
				if(!restore_console_size) {
					GetConsoleScreenBufferInfo(hConOut, &csbi);
					scr_top = csbi.srWindow.Top;
				}
				co.X = mem[0x450 + CPU_BH * 2];
				co.Y = mem[0x451 + CPU_BH * 2] + scr_top;
				SetConsoleCursorPosition(hConOut, co);
				cursor_moved_by_crtc = false;
			}
			GetConsoleScreenBufferInfo(hConOut, &csbi);
			co.X = csbi.dwCursorPosition.X;
			co.Y = csbi.dwCursorPosition.Y;
			WORD wAttributes = csbi.wAttributes;
			
			if(tmp[1] == 'D') {
				co.Y++;
			} else if(tmp[1] == 'E') {
				co.X = 0;
				co.Y++;
			} else if(tmp[1] == 'M') {
				co.Y--;
			} else if(tmp[1] == '*') {
				SET_RECT(rect, 0, csbi.srWindow.Top, csbi.dwSize.X - 1, csbi.srWindow.Bottom);
				WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
				co.X = 0;
				co.Y = csbi.srWindow.Top;
			} else if(tmp[1] == '[') {
				int param[256], params = 0;
				memset(param, 0, sizeof(param));
				for(int i = 2, flag = 0; i < p; i++) {
					if(tmp[i] >= '0' && tmp[i] <= '9') {
						param[params] *= 10;
						param[params] += tmp[i] - '0';
						flag = 1;
					} else {
						if(flag) {
							params++;
						}
						flag = 0;
					}
				}
				if(data == 'A') {
					co.Y -= (params == 0) ? 1 : param[0];
				} else if(data == 'B') {
					co.Y += (params == 0) ? 1 : param[0];
				} else if(data == 'C') {
					co.X += (params == 0) ? 1 : param[0];
				} else if(data == 'D') {
					co.X -= (params == 0) ? 1 : param[0];
				} else if(data == 'H' || data == 'f') {
					co.X = (param[1] == 0 ? 1 : param[1]) - 1;
					co.Y = (param[0] == 0 ? 1 : param[0]) - 1 + csbi.srWindow.Top;
				} else if(data == 'J') {
					clear_scr_buffer(csbi.wAttributes);
					if(param[0] == 0) {
						SET_RECT(rect, co.X, co.Y, csbi.dwSize.X - 1, co.Y);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
						if(co.Y < csbi.srWindow.Bottom) {
							SET_RECT(rect, 0, co.Y + 1, csbi.dwSize.X - 1, csbi.srWindow.Bottom);
							WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
						}
					} else if(param[0] == 1) {
						if(co.Y > csbi.srWindow.Top) {
							SET_RECT(rect, 0, csbi.srWindow.Top, csbi.dwSize.X - 1, co.Y - 1);
							WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
						}
						SET_RECT(rect, 0, co.Y, co.X, co.Y);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					} else if(param[0] == 2) {
						SET_RECT(rect, 0, csbi.srWindow.Top, csbi.dwSize.X - 1, csbi.srWindow.Bottom);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
						co.X = co.Y = 0;
					}
				} else if(data == 'K') {
					clear_scr_buffer(csbi.wAttributes);
					if(param[0] == 0) {
						SET_RECT(rect, co.X, co.Y, csbi.dwSize.X - 1, co.Y);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					} else if(param[0] == 1) {
						SET_RECT(rect, 0, co.Y, co.X, co.Y);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					} else if(param[0] == 2) {
						SET_RECT(rect, 0, co.Y, csbi.dwSize.X - 1, co.Y);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					}
				} else if(data == 'L') {
					if(params == 0) {
						param[0] = 1;
					}
					SET_RECT(rect, 0, co.Y, csbi.dwSize.X - 1, csbi.srWindow.Bottom);
					ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					SET_RECT(rect, 0, co.Y + param[0], csbi.dwSize.X - 1, csbi.srWindow.Bottom);
					WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					clear_scr_buffer(csbi.wAttributes);
					SET_RECT(rect, 0, co.Y, csbi.dwSize.X - 1, co.Y + param[0] - 1);
					WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					co.X = 0;
				} else if(data == 'M') {
					if(params == 0) {
						param[0] = 1;
					}
					if(co.Y + param[0] > csbi.srWindow.Bottom) {
						clear_scr_buffer(csbi.wAttributes);
						SET_RECT(rect, 0, co.Y, csbi.dwSize.X - 1, csbi.srWindow.Bottom);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
					} else {
						SET_RECT(rect, 0, co.Y + param[0], csbi.dwSize.X - 1, csbi.srWindow.Bottom);
						ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
						SET_RECT(rect, 0, co.Y, csbi.dwSize.X - 1, csbi.srWindow.Bottom);
						WriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
						clear_scr_buffer(csbi.wAttributes);
					}
					co.X = 0;
				} else if(data == 'h') {
					if(tmp[2] == '>' && tmp[3] == '5') {
						ci_new.bVisible = FALSE;
					}
				} else if(data == 'l') {
					if(tmp[2] == '>' && tmp[3] == '5') {
						ci_new.bVisible = TRUE;
					}
				} else if(data == 'm') {
					wAttributes = (params == 0) ? (FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE) : csbi.wAttributes;
					int reverse = 0, hidden = 0;
					for(int i = 0; i < params; i++) {
						if(param[i] == 0) {
							wAttributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
							reverse = hidden = 0;
						} else if(param[i] == 1) {
							wAttributes |= FOREGROUND_INTENSITY;
						} else if(param[i] == 4) {
							wAttributes |= COMMON_LVB_UNDERSCORE;
						} else if(param[i] == 7) {
							reverse = 1;
						} else if(param[i] == 8 || param[i] == 16) {
							hidden = 1;
						} else if((param[i] >= 17 && param[i] <= 23) || (param[i] >= 30 && param[i] <= 37)) {
							wAttributes &= ~(FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
							if(param[i] >= 17 && param[i] <= 23) {
								param[i] -= 16;
							} else {
								param[i] -= 30;
							}
							if(param[i] & 1) {
								wAttributes |= FOREGROUND_RED;
							}
							if(param[i] & 2) {
								wAttributes |= FOREGROUND_GREEN;
							}
							if(param[i] & 4) {
								wAttributes |= FOREGROUND_BLUE;
							}
						} else if(param[i] >= 40 && param[i] <= 47) {
							wAttributes &= ~(BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE);
							if((param[i] - 40) & 1) {
								wAttributes |= BACKGROUND_RED;
							}
							if((param[i] - 40) & 2) {
								wAttributes |= BACKGROUND_GREEN;
							}
							if((param[i] - 40) & 4) {
								wAttributes |= BACKGROUND_BLUE;
							}
						}
					}
					if(reverse) {
						if((wAttributes & 7) == ((wAttributes >> 4) & 7)) {
							if((wAttributes & 7) == 0) {
								wAttributes &= ~0xff;
								wAttributes |= BACKGROUND_RED | BACKGROUND_GREEN | BACKGROUND_BLUE;
							} else if((wAttributes & 7) == 7) {
								wAttributes &= ~0xff;
								wAttributes |= FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
							} else {
								wAttributes &= ~0x0f;
							}
						} else {
							wAttributes = (wAttributes & ~0xff) | ((wAttributes & 0xf0) >> 4) | ((wAttributes & 0x0f) << 4);
						}
					}
					if(hidden) {
						wAttributes &= ~0x0f;
						wAttributes |= (wAttributes >> 4) & 0x0f;
					}
				} else if(data == 'n') {
					if(param[0] == 6) {
						my_snprintf(cpr_buf, sizeof(cpr_buf), "\x1b[%d;%dR", co.Y + 1, co.X + 1);
						cpr_pos = 0;
					}
				} else if(data == 's') {
					stored_x = co.X;
					stored_y = co.Y;
					stored_a = wAttributes;
				} else if(data == 'u') {
					co.X = stored_x;
					co.Y = stored_y;
					wAttributes = stored_a;
				}
			}
			if(co.X < 0) {
				co.X = 0;
			} else if(co.X >= csbi.dwSize.X) {
				co.X = csbi.dwSize.X - 1;
			}
			if(co.Y < csbi.srWindow.Top) {
				co.Y = csbi.srWindow.Top;
			} else if(co.Y > csbi.srWindow.Bottom) {
				co.Y = csbi.srWindow.Bottom;
			}
			if(co.X != csbi.dwCursorPosition.X || co.Y != csbi.dwCursorPosition.Y) {
				SetConsoleCursorPosition(hConOut, co);
				mem[0x450 + mem[0x462] * 2] = co.X;
				mem[0x451 + mem[0x462] * 2] = co.Y - csbi.srWindow.Top;
				cursor_moved = false;
			}
			if(wAttributes != csbi.wAttributes) {
				SetConsoleTextAttribute(hConOut, wAttributes);
			}
			p = is_esc = 0;
		}
		return;
	} else {
		if(msdos_lead_byte_check(data)) {
			is_kanji = 1;
			return;
		} else if(data == 0x1b && !msdos_symbol_code_check(data, int_num, reg_ah)) {
			is_esc = 1;
			return;
		}
	}
	
	DWORD q = 0, num;
	is_kanji = 0;
	for(int i = 0; i < p; i++) {
		UINT8 c = tmp[i];
		if(is_kanji) {
			is_kanji = 0;
		} else if(msdos_lead_byte_check(c)) {
			is_kanji = 1;
		} else if(msdos_ctrl_code_check(c, int_num, reg_ah)) {
			out[q++] = '^';
			c += 'A' - 1;
		}
		out[q++] = c;
	}
	out[q] = '\0';
	
	if(cursor_moved_by_crtc) {
		if(!restore_console_size && !use_vt) {
			GetConsoleScreenBufferInfo(hConOut, &csbi);
			scr_top = csbi.srWindow.Top;
		}
		co.X = mem[0x450 + CPU_BH * 2];
		co.Y = mem[0x451 + CPU_BH * 2] + scr_top;
		MySetConsoleCursorPosition(hConOut, co);
		cursor_moved_by_crtc = false;
	}
	if(q == 1 && msdos_symbol_code_check(out[0], int_num, reg_ah)) {
		const char *dummy = " ";
		WriteConsoleA(hConOut, dummy, 1, &num, NULL);
		MyGetConsoleScreenBufferInfo(hConOut, &csbi);
		if(csbi.dwCursorPosition.X > 0) {
			co.X = csbi.dwCursorPosition.X - 1;
			co.Y = csbi.dwCursorPosition.Y;
		} else if(csbi.dwCursorPosition.Y > 0) {
			co.X = csbi.dwSize.X - 1;
			co.Y = csbi.dwCursorPosition.Y - 1;
		} else {
			// XXX: in usually we should not reach here
			co.X = co.Y = 0;
		}
		MySetConsoleCursorPosition(hConOut, co);
		WriteConsoleA(hConOut, out, 1, &num, NULL);
	} else if(q == 1 && out[0] == 0x08) {
		// back space
		MyGetConsoleScreenBufferInfo(hConOut, &csbi);
		if(csbi.dwCursorPosition.X > 0) {
			co.X = csbi.dwCursorPosition.X - 1;
			co.Y = csbi.dwCursorPosition.Y;
			MySetConsoleCursorPosition(hConOut, co);
		} else if(csbi.dwCursorPosition.Y > 0) {
			co.X = csbi.dwSize.X - 1;
			co.Y = csbi.dwCursorPosition.Y - 1;
			MySetConsoleCursorPosition(hConOut, co);
		} else {
			WriteConsoleA(hConOut, out, 1, &num, NULL); // to make sure
		}
	} else {
		WriteConsoleA(hConOut, out, q, &num, NULL);
	}
	p = 0;
	
	if(!restore_console_size && !use_vt) {
		GetConsoleScreenBufferInfo(hConOut, &csbi);
		scr_top = csbi.srWindow.Top;
	}
	cursor_moved = true;
}

void msdos_printf(FILE *fp, const char *format, ...)
{
	char buffer[8192];
	va_list ap;
	va_start(ap, format);
	vsprintf(buffer, format, ap);
	va_end(ap);
	
	for(int i = 0; i < (int)strlen(buffer); i++) {
		if(fp != NULL) {
			fputc(buffer[i], fp);
		} else {
			msdos_putch(buffer[i], 0x21, 0x09);
		}
	}
}

int msdos_aux_in()
{
	msdos_stdio_reopen();
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(3, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid && !eof(fd)) {
		char data = 0;
		msdos_read(process, fd, &data, 1);
		return(data);
	} else {
		return(EOF);
	}
}

void msdos_aux_out(char data)
{
	msdos_stdio_reopen();
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(3, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		msdos_write(fd, &data, 1);
	}
}

void msdos_prn_out(char data)
{
	msdos_stdio_reopen();
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(4, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		msdos_write(fd, &data, 1);
	}
}

// memory control

mcb_t *msdos_mcb_create(int mcb_seg, UINT8 mz, UINT16 psp, int paragraphs, const char *prog_name = NULL)
{
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	
	mcb->mz = mz;
	mcb->psp = psp;
	mcb->paragraphs = paragraphs;
	
	if(prog_name != NULL) {
		memset(mcb->prog_name, 0, 8);
		memcpy(mcb->prog_name, prog_name, min(8, strlen(prog_name)));
	}
	return(mcb);
}

void msdos_mcb_check(mcb_t *mcb)
{
	if(!(mcb->mz == 'M' || mcb->mz == 'Z')) {
		#if 0
			// shutdown now !!!
			fatalerror("broken memory control block\n");
		#else
			// return error code and continue
			throw(0x07); // broken memory control block
		#endif
	}
}

void msdos_mem_split(int seg, int paragraphs)
{
	int mcb_seg = seg - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	msdos_mcb_check(mcb);
	
	if(mcb->paragraphs > paragraphs) {
		int new_seg = mcb_seg + 1 + paragraphs;
		int new_paragraphs = mcb->paragraphs - paragraphs - 1;
		
		msdos_mcb_create(new_seg, mcb->mz, 0, new_paragraphs);
		mcb->mz = 'M';
		mcb->paragraphs = paragraphs;
	}
}

void msdos_mem_merge(int seg)
{
	int mcb_seg = seg - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	msdos_mcb_check(mcb);
	
	while(1) {
		if(mcb->mz == 'Z') {
			break;
		}
		int next_seg = mcb_seg + 1 + mcb->paragraphs;
		mcb_t *next_mcb = (mcb_t *)(mem + (next_seg << 4));
		msdos_mcb_check(next_mcb);
		
		if(next_mcb->psp != 0) {
			break;
		}
		mcb->mz = next_mcb->mz;
		mcb->paragraphs = mcb->paragraphs + 1 + next_mcb->paragraphs;
	}
}

int msdos_mem_alloc(int mcb_seg, int paragraphs)
{
	while(1) {
		mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
		int found_seg = 0;
		
		if(mcb->psp == 0) {
			msdos_mem_merge(mcb_seg + 1);
		} else {
			msdos_mcb_check(mcb);
		}
		if(mcb->mz != 'Z') {
			// check if the next is dummy MCB to link to UMB
			if((malloc_strategy & 0x0f) >= 2 && (mcb->paragraphs >= paragraphs) && !mcb->psp) {
				found_seg = mcb_seg;
			}
		}
		if((malloc_strategy & 0x0f) >= 2 && found_seg) {
			mcb = (mcb_t *)(mem + (found_seg << 4));
			msdos_mem_split(found_seg + 1, mcb->paragraphs - paragraphs - 1);
			int next_seg = found_seg + 1 + mcb->paragraphs;
			((mcb_t *)(mem + (next_seg << 4)))->psp = current_psp;
			return(next_seg + 1);
		}
		if(mcb->psp == 0 && mcb->paragraphs >= paragraphs) {
			msdos_mem_split(mcb_seg + 1, paragraphs);
			mcb->psp = current_psp;
			return(mcb_seg + 1);
		}
		if(mcb->mz == 'Z') {
			break;
		}
		mcb_seg += 1 + mcb->paragraphs;
	}
	return(-1);
}

int msdos_mem_realloc(int seg, int paragraphs, int *max_paragraphs, bool recover_size = true)
{
	int mcb_seg = seg - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	msdos_mcb_check(mcb);
	int current_paragraphs = mcb->paragraphs;
	
	msdos_mem_merge(seg);
	if(paragraphs > mcb->paragraphs) {
		if(max_paragraphs) {
			*max_paragraphs = mcb->paragraphs;
		}
		if(recover_size) {
			msdos_mem_split(seg, current_paragraphs);
		}
		return(-1);
	}
	msdos_mem_split(seg, paragraphs);
	return(0);
}

void msdos_mem_free(int seg, bool merge = true)
{
	int mcb_seg = seg - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	msdos_mcb_check(mcb);
	
	if(merge) {
		msdos_mem_merge(seg);
	}
	mcb->psp = 0;
}

int msdos_mem_get_free(int mcb_seg)
{
	int max_paragraphs = 0;
	
	while(1) {
		mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
		
		msdos_mcb_check(mcb);
		
		if(mcb->mz != 'Z') {
			int next_seg = mcb_seg + 1 + mcb->paragraphs;
			mcb_t *next_mcb = (mcb_t *)(mem + (next_seg << 4));
		}
		if(mcb->psp == 0 && mcb->paragraphs > max_paragraphs) {
			max_paragraphs = mcb->paragraphs;
		}
		if(mcb->mz == 'Z') {
			break;
		}
		mcb_seg += 1 + mcb->paragraphs;
	}
	return(max_paragraphs > 0x7fff && limit_max_memory ? 0x7fff : max_paragraphs);
}

void msdos_mem_recover_mcb(int mcb_seg)
{
	// recover the broken MCB
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	
	if(mcb_seg < (MEMORY_END >> 4)) {
		mcb->mz = 'M';
		mcb->paragraphs = (MEMORY_END >> 4) - mcb_seg - 2;
		
		if(((dos_info_t *)(mem + DOS_INFO_TOP))->umb_linked & 0x01) {
			msdos_mcb_create((MEMORY_END >> 4) - 1, 'M', PSP_SYSTEM, (UMB_TOP >> 4) - (MEMORY_END >> 4), "SC");
		} else {
			msdos_mcb_create((MEMORY_END >> 4) - 1, 'Z', PSP_SYSTEM, 0, "SC");
		}
	} else {
		mcb->mz = 'Z';
		mcb->paragraphs = (UMB_END >> 4) - mcb_seg - 1;
	}
}

int msdos_mem_get_last_mcb(int mcb_seg, UINT16 psp)
{
	int last_seg = -1;
	
	while(1) {
		mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
		msdos_mcb_check(mcb);
		int next_seg = mcb_seg + 1 + mcb->paragraphs;
		
		if(mcb->psp == psp) {
			last_seg = mcb_seg;
		}
		if(mcb->mz == 'M') {
			// check if this mcb is broken
			mcb_t *next_mcb = (mcb_t *)(mem + (next_seg << 4));
			if(!(next_mcb->mz == 'M' || next_mcb->mz == 'Z')) {
				// recover the broken MCB
				msdos_mem_recover_mcb(mcb_seg);
			}
		}
		if(mcb->mz == 'Z') {
			break;
		}
		mcb_seg = next_seg;
	}
	return(last_seg);
}

int msdos_mem_get_umb_linked()
{
#if 0
	mcb_t *mcb = (mcb_t *)(mem + MEMORY_END - 16);
	msdos_mcb_check(mcb);
	
	if(mcb->mz == 'M') {
		return(-1);
	}
	return(0);
#else
	return (((dos_info_t *)(mem + DOS_INFO_TOP))->umb_linked & 0x01);
#endif
}

void msdos_mem_link_umb()
{
	mcb_t *mcb = (mcb_t *)(mem + MEMORY_END - 16);
	msdos_mcb_check(mcb);
	
	mcb->mz = 'M';
	mcb->paragraphs = (UMB_TOP >> 4) - (MEMORY_END >> 4);
	
	((dos_info_t *)(mem + DOS_INFO_TOP))->umb_linked |= 0x01;
}

void msdos_mem_unlink_umb()
{
	mcb_t *mcb = (mcb_t *)(mem + MEMORY_END - 16);
	msdos_mcb_check(mcb);
	
	mcb->mz = 'Z';
	mcb->paragraphs = 0;
	
	((dos_info_t *)(mem + DOS_INFO_TOP))->umb_linked &= ~0x01;
}

#ifdef SUPPORT_HMA

hma_mcb_t *msdos_hma_mcb_create(int offset, int owner, int size, int next)
{
	hma_mcb_t *mcb = (hma_mcb_t *)(mem + 0xffff0 + offset);
	
	mcb->ms[0] = 'M';
	mcb->ms[1] = 'S';
	mcb->owner = owner;
	mcb->size = size;
	mcb->next = next;
	return(mcb);
}

bool msdos_is_hma_mcb_valid(hma_mcb_t *mcb)
{
	return(mcb->ms[0] == 'M' && mcb->ms[1] == 'S');
}

int msdos_hma_mem_split(int offset, int size)
{
	hma_mcb_t *mcb = (hma_mcb_t *)(mem + 0xffff0 + offset);
	
	if(!msdos_is_hma_mcb_valid(mcb)) {
		return(-1);
	}
	if(mcb->size >= size + 0x10) {
		int new_offset = offset + 0x10 + size;
		int new_size = mcb->size - 0x10 - size;
		
		msdos_hma_mcb_create(new_offset, 0, new_size, mcb->next);
		mcb->size = size;
		mcb->next = new_offset;
		return(0);
	}
	return(-1);
}

void msdos_hma_mem_merge(int offset)
{
	hma_mcb_t *mcb = (hma_mcb_t *)(mem + 0xffff0 + offset);
	
	if(!msdos_is_hma_mcb_valid(mcb)) {
		return;
	}
	while(1) {
		if(mcb->next == 0) {
			break;
		}
		hma_mcb_t *next_mcb = (hma_mcb_t *)(mem + 0xffff0 + mcb->next);
		
		if(!msdos_is_hma_mcb_valid(next_mcb)) {
			return;
		}
		if(next_mcb->owner != 0) {
			break;
		}
		mcb->size += 0x10 + next_mcb->size;
		mcb->next = next_mcb->next;
	}
}

int msdos_hma_mem_alloc(int size, UINT16 owner)
{
	int offset = 0x10; // first MCB in HMA
	
	while(1) {
		hma_mcb_t *mcb = (hma_mcb_t *)(mem + 0xffff0 + offset);
		
		if(!msdos_is_hma_mcb_valid(mcb)) {
			return(-1);
		}
		if(mcb->owner == 0) {
			msdos_hma_mem_merge(offset);
		}
		if(mcb->owner == 0 && mcb->size >= size) {
			msdos_hma_mem_split(offset, size);
			mcb->owner = owner;
			return(offset);
		}
		if(mcb->next == 0) {
			break;
		}
		offset = mcb->next;
	}
	return(-1);
}

int msdos_hma_mem_realloc(int offset, int size)
{
	hma_mcb_t *mcb = (hma_mcb_t *)(mem + 0xffff0 + offset);
	
	if(!msdos_is_hma_mcb_valid(mcb)) {
		return(-1);
	}
	if(mcb->size < size) {
		return(-1);
	}
	msdos_hma_mem_split(offset, size);
	return(0);
}

void msdos_hma_mem_free(int offset)
{
	hma_mcb_t *mcb = (hma_mcb_t *)(mem + 0xffff0 + offset);
	
	if(!msdos_is_hma_mcb_valid(mcb)) {
		return;
	}
	mcb->owner = 0;
	msdos_hma_mem_merge(offset);
}

int msdos_hma_mem_get_free(int *available_offset)
{
	int offset = 0x10; // first MCB in HMA
	int size = 0;
	
	while(1) {
		hma_mcb_t *mcb = (hma_mcb_t *)(mem + 0xffff0 + offset);
		
		if(!msdos_is_hma_mcb_valid(mcb)) {
			return(0);
		}
		if(mcb->owner == 0 && size < mcb->size) {
			if(available_offset != NULL) {
				*available_offset = offset;
			}
			size = mcb->size;
		}
		if(mcb->next == 0) {
			break;
		}
		offset = mcb->next;
	}
	return(size);
}

#endif

// environment

void msdos_env_set_argv(int env_seg, const char *argv)
{
	char *env = (char *)(mem + (env_seg << 4));
	char *dst = env;
	
	while(1) {
		if(dst[0] == 0) {
			break;
		}
		dst += strlen(dst) + 1;
	}
	*dst++ = 0; // end of environment
	*dst++ = 1; // top of argv[0]
	*dst++ = 0;
	memcpy(dst, argv, strlen(argv));
	dst += strlen(argv);
	*dst++ = 0;
	*dst++ = 0;
	
	if(dst - env > env_size) {
		fatalerror("not enough variable table size (size:%d written:%d)\nspecify /E:nnnn option to COMMAND.COM to make the table enlarge\n", env_size, (int)(dst - env));
	}
}

void msdos_env_get_argv(int env_seg, char *argv)
{
	char *env = (char *)(mem + (env_seg << 4));
	
	argv[0] = '\0';
	
	while(1) {
		if(env[0] == 0) {
			if(env[1] == 1 && env[2] == 0) {
				strcpy(argv, env + 3);
			}
			return;
		}
		env += strlen(env) + 1;
	}
}

const char *msdos_env_get(int env_seg, const char *name)
{
	char *env = (char *)(mem + (env_seg << 4));
	size_t name_len = strlen(name);
	
	while(1) {
		if(env[0] == 0 || my_strchr(env, '=') == NULL) {
			break;
		}
		if(_strnicmp(env, name, name_len) == 0 && env[name_len] == '=') {
			return(env + name_len + 1);
		}
		env += strlen(env) + 1;
	}
	return(NULL);
}

void msdos_env_set(int env_seg, const char *name, const char *value)
{
	char *src = (char *)file_buffer;
	char *env = (char *)(mem + (env_seg << 4));
	char *dst = env;
	char argv[MAX_PATH];
	int done = 0;
	size_t name_len = strlen(name);
	
	memcpy(src, env, env_size);
	src[env_size] = '\0';
	msdos_env_get_argv(env_seg, argv);
	memset(dst, 0, env_size);
	
	while(1) {
		if(src[0] == 0 || my_strchr(src, '=') == NULL) {
			break;
		}
		if(_strnicmp(src, name, name_len) == 0 && src[name_len] == '=') {
			if(value[0] != '\0') {
				sprintf(dst, "%s=%s", name, value);
				dst += strlen(dst) + 1;
			}
			done = 1;
		} else {
			sprintf(dst, "%s", src);
			dst += strlen(dst) + 1;
		}
		src += strlen(src) + 1;
	}
	if(!done && value[0] != '\0') {
		sprintf(dst, "%s=%s", name, value);
		dst += strlen(dst) + 1;
	}
	*dst++ = 0; // end of environment
	*dst++ = 1; // top of argv[0]
	*dst++ = 0;
	memcpy(dst, argv, strlen(argv));
	dst += strlen(argv);
	*dst++ = 0;
	*dst++ = 0;
	
	if(dst - env > env_size) {
		fatalerror("not enough variable table size (size:%d written:%d)\nspecify /E:nnnn option to COMMAND.COM to make the table enlarge\n", env_size, (int)(dst - env));
	}
}

const char *msdos_default_comspec()
{
	static char tmp[MAX_PATH] = {0};
	
	if(tmp[0] == '\0') {
		if(true_major_version == 5 && true_minor_version == 50) {
			my_strcpy_s(tmp, sizeof(tmp), "C:\\WINNT\\SYSTEM32\\COMMAND.COM");
		} else {
			my_strcpy_s(tmp, sizeof(tmp), "C:\\COMMAND.COM");
		}
	}
	return(tmp);
}

const char *msdos_comspec_value(int env_seg)
{
	static char tmp[MAX_PATH];
	const char *env = msdos_env_get(env_seg, "COMSPEC");
	
	if(env != NULL && _stricmp(env, msdos_default_comspec()) != 0) {
		my_strcpy_s(tmp, sizeof(tmp), env);
	} else {
		my_strcpy_s(tmp, sizeof(tmp), msdos_default_comspec());
	}
	return(tmp);
}

const char *msdos_comspec_path(int env_seg)
{
	static char tmp[MAX_PATH];
	const char *env = msdos_env_get(env_seg, "COMSPEC");
	
	if(env != NULL && _stricmp(env, msdos_default_comspec()) != 0) {
		my_strcpy_s(tmp, sizeof(tmp), env);
	} else {
		my_strcpy_s(tmp, sizeof(tmp), comspec_path);
	}
	return(tmp);
}

bool msdos_search_command_file(const char *command, const char *env_path, char *dest_path, bool first_process)
{
	char path[MAX_PATH], token[MAX_PATH];
	const char *sep = NULL;
	
	if(!check_file_extension(command, NULL)) {
		// first process must be COM/EXE/BAT file, but child process may be not
		// for example XCOPY/XCOPY32 starts XCOPY32.MOD as child process
		if(first_process && !check_file_extension(command, ".COM") && !check_file_extension(command, ".EXE") && !check_file_extension(command, ".BAT")) {
			return false;
		}
		my_strcpy_s(path, sizeof(path), command);
		if(my_access(path, 0) != 0 && my_strchr(command, ':') == NULL && my_strchr(command, '\\') == NULL) {
			// search path in parent environments
			const char *env = env_path;
			while(env != NULL && *env != '\0') {
				if((sep = my_strchr(env, ';')) != NULL) {
					int len = sep - env;
					memcpy(token, env, len);
					token[len] = '\0';
					env = sep + 1;
				} else {
					my_strcpy_s(token, sizeof(token), env);
					env += strlen(env);
				}
				if(token[0] != '\0') {
					my_strcpy_s(path, sizeof(path), msdos_combine_path(token, command));
					if(my_access(path, 0) == 0) {
						break;
					}
				}
			}
		}
	} else {
		// no file extension specified, expect COM/EXE/BAT extension is omitted
		my_snprintf(path, sizeof(path), "%s.COM", command);
		if(my_access(path, 0) != 0) {
			my_snprintf(path, sizeof(path), "%s.EXE", command);
			if(my_access(path, 0) != 0) {
				my_snprintf(path, sizeof(path), "%s.BAT", command);
				if(my_access(path, 0) != 0 && my_strchr(command, ':') == NULL && my_strchr(command, '\\') == NULL) {
					// search path in parent environments
					const char *env = env_path;
					while(env != NULL && *env != '\0') {
						if((sep = my_strchr(env, ';')) != NULL) {
							int len = sep - env;
							memcpy(token, env, len);
							token[len] = '\0';
							env = sep + 1;
						} else {
							my_strcpy_s(token, sizeof(token), env);
							env += strlen(env);
						}
						if(token[0] != '\0') {
							my_snprintf(path, sizeof(path), "%s.COM", msdos_combine_path(token, command));
							if(my_access(path, 0) == 0) {
								break;
							}
							my_snprintf(path, sizeof(path), "%s.EXE", msdos_combine_path(token, command));
							if(my_access(path, 0) == 0) {
								break;
							}
							my_snprintf(path, sizeof(path), "%s.BAT", msdos_combine_path(token, command));
							if(my_access(path, 0) == 0) {
								break;
							}
						}
					}
				}
			}
		}
	}
	if(my_access(path, 0) == 0) {
		strcpy(dest_path, path);
		return(true);
	}
	return(false);
}

bool msdos_search_command_file(const char *command, int env_seg, char *dest_path, bool first_process)
{
	return(msdos_search_command_file(command, msdos_env_get(env_seg, "PATH"), dest_path, first_process));
}

// error message

const char *taiwanese_from_big5_to_ibm5550(const char *cp950_msg)
{
	static char cp938_msg[1024] = {0};
	wchar_t utf16_msg[1024];
	
	// Big5 (950) -> IBM5550 Taiwan (20003)
	MultiByteToWideChar(950, 0, cp950_msg, -1, utf16_msg, 1024);
	WideCharToMultiByte(20003, 0, utf16_msg, -1, cp938_msg, 1024, NULL, NULL);
	return cp938_msg;
}

const char *msdos_standard_error_message(UINT16 code, bool allow_unknown = true)
{
	USHORT lang = get_message_lang();
	
	for(int i = 0; i < array_length(standard_error_table); i++) {
		if(standard_error_table[i].code == code || (allow_unknown && standard_error_table[i].code == (UINT16)-1)) {
			const char *message = NULL;
			if(lang == LANG_FRENCH) {
				return (const char *)standard_error_table[i].message_french;
			} else if(lang == LANG_GERMAN) {
				return (const char *)standard_error_table[i].message_german;
			} else if(lang == LANG_ITALIAN) {
				return (const char *)standard_error_table[i].message_italian;
			} else if(lang == LANG_DUTCH) {
				return (const char *)standard_error_table[i].message_dutch;
			} else if(lang == LANG_DANISH) {
				return (const char *)standard_error_table[i].message_danish;
			} else if(lang == LANG_SWEDISH) {
				return (const char *)standard_error_table[i].message_swedish;
			} else if(lang == LANG_FINNISH) {
				return (const char *)standard_error_table[i].message_finnish;
			} else if(lang == LANG_RUSSIAN) {
				return (const char *)standard_error_table[i].message_russian;
			} else if(lang == LANG_SPANISH) {
				return (const char *)standard_error_table[i].message_spanish;
			} else if(lang == LANG_PORTUGUESE) {
				return (const char *)standard_error_table[i].message_portuguese;
			} else if(lang == LANG_BRAZILIAN) {
				return (const char *)standard_error_table[i].message_brazilian;
			} else if(lang == LANG_JAPANESE) {
				return (const char *)standard_error_table[i].message_japanese;
			} else if(lang == LANG_KOREAN) {
				return (const char *)standard_error_table[i].message_korean;
			} else if(lang == LANG_CHINESE) {
				return (const char *)standard_error_table[i].message_chinese;
			} else if(lang == LANG_TAIWANESE) {
				return (const char *)standard_error_table[i].message_taiwanese;
			} else if(lang == LANG_TAIWANESE_IBM5550) {
				return taiwanese_from_big5_to_ibm5550((const char *)standard_error_table[i].message_taiwanese);
			}
			return standard_error_table[i].message_english;
		}
	}
	// we should not reach here :-(
	return NULL;
}

const char *msdos_critical_error_message(UINT16 code, bool allow_unknown = true)
{
	USHORT lang = get_message_lang();
	
	for(int i = 0; i < array_length(critical_error_table); i++) {
		if(critical_error_table[i].code == code || (allow_unknown && critical_error_table[i].code == (UINT16)-1)) {
			const char *message = NULL;
			if(lang == LANG_FRENCH) {
				return (const char *)critical_error_table[i].message_french;
			} else if(lang == LANG_GERMAN) {
				return (const char *)critical_error_table[i].message_german;
			} else if(lang == LANG_ITALIAN) {
				return (const char *)critical_error_table[i].message_italian;
			} else if(lang == LANG_DUTCH) {
				return (const char *)critical_error_table[i].message_dutch;
			} else if(lang == LANG_DANISH) {
				return (const char *)critical_error_table[i].message_danish;
			} else if(lang == LANG_SWEDISH) {
				return (const char *)critical_error_table[i].message_swedish;
			} else if(lang == LANG_FINNISH) {
				return (const char *)critical_error_table[i].message_finnish;
			} else if(lang == LANG_RUSSIAN) {
				return (const char *)critical_error_table[i].message_russian;
			} else if(lang == LANG_SPANISH) {
				return (const char *)critical_error_table[i].message_spanish;
			} else if(lang == LANG_PORTUGUESE) {
				return (const char *)critical_error_table[i].message_portuguese;
			} else if(lang == LANG_BRAZILIAN) {
				return (const char *)critical_error_table[i].message_brazilian;
			} else if(lang == LANG_JAPANESE) {
				return (const char *)critical_error_table[i].message_japanese;
			} else if(lang == LANG_KOREAN) {
				return (const char *)critical_error_table[i].message_korean;
			} else if(lang == LANG_CHINESE) {
				return (const char *)critical_error_table[i].message_chinese;
			} else if(lang == LANG_TAIWANESE) {
				return (const char *)critical_error_table[i].message_taiwanese;
			} else if(lang == LANG_TAIWANESE_IBM5550) {
				return taiwanese_from_big5_to_ibm5550((const char *)critical_error_table[i].message_taiwanese);
			}
			return critical_error_table[i].message_english;
		}
	}
	// we should not reach here :-(
	return NULL;
}

const char *msdos_param_error_message(UINT16 code, bool allow_unknown = true)
{
	USHORT lang = get_message_lang();
	
	for(int i = 0; i < array_length(param_error_table); i++) {
		if(param_error_table[i].code == code || (allow_unknown && param_error_table[i].code == (UINT16)-1)) {
			const char *message = NULL;
			if(lang == LANG_FRENCH) {
				return (const char *)param_error_table[i].message_french;
			} else if(lang == LANG_GERMAN) {
				return (const char *)param_error_table[i].message_german;
			} else if(lang == LANG_ITALIAN) {
				return (const char *)param_error_table[i].message_italian;
			} else if(lang == LANG_DUTCH) {
				return (const char *)param_error_table[i].message_dutch;
			} else if(lang == LANG_DANISH) {
				return (const char *)param_error_table[i].message_danish;
			} else if(lang == LANG_SWEDISH) {
				return (const char *)param_error_table[i].message_swedish;
			} else if(lang == LANG_FINNISH) {
				return (const char *)param_error_table[i].message_finnish;
			} else if(lang == LANG_RUSSIAN) {
				return (const char *)param_error_table[i].message_russian;
			} else if(lang == LANG_SPANISH) {
				return (const char *)param_error_table[i].message_spanish;
			} else if(lang == LANG_PORTUGUESE) {
				return (const char *)param_error_table[i].message_portuguese;
			} else if(lang == LANG_BRAZILIAN) {
				return (const char *)param_error_table[i].message_brazilian;
			} else if(lang == LANG_JAPANESE) {
				return (const char *)param_error_table[i].message_japanese;
			} else if(lang == LANG_KOREAN) {
				return (const char *)param_error_table[i].message_korean;
			} else if(lang == LANG_CHINESE) {
				return (const char *)param_error_table[i].message_chinese;
			} else if(lang == LANG_TAIWANESE) {
				return (const char *)param_error_table[i].message_taiwanese;
			} else if(lang == LANG_TAIWANESE_IBM5550) {
				return taiwanese_from_big5_to_ibm5550((const char *)param_error_table[i].message_taiwanese);
			}
			return param_error_table[i].message_english;
		}
	}
	// we should not reach here :-(
	return NULL;
}

// process

psp_t *msdos_psp_create(int psp_seg, UINT16 mcb_seg, UINT16 parent_seg, UINT16 env_seg)
{
	psp_t *psp = (psp_t *)(mem + (psp_seg << 4));
	
	memset(psp, 0, PSP_SIZE);
	psp->exit[0] = 0xcd;
	psp->exit[1] = 0x20;
	psp->first_mcb = mcb_seg;
#if 1
	psp->call5[0] = 0xcd;	// int 30h
	psp->call5[1] = 0x30;
	psp->call5[2] = 0xc3;	// ret
#else
	psp->call5[0] = 0x8a;	// mov ah, cl
	psp->call5[1] = 0xe1;
	psp->call5[2] = 0xcd;	// int 21h
	psp->call5[3] = 0x21;
	psp->call5[4] = 0xc3;	// ret
#endif
	psp->int_22h.dw = *(UINT32 *)(mem + 4 * 0x22);
	psp->int_23h.dw = *(UINT32 *)(mem + 4 * 0x23);
	psp->int_24h.dw = *(UINT32 *)(mem + 4 * 0x24);
	psp->parent_psp = parent_seg;
	if(parent_seg == (UINT16)-1) {
		for(int i = 0; i < 20; i++) {
			if(file_handler[i].valid) {
				psp->file_table[i] = i;
			} else {
				psp->file_table[i] = 0xff;
			}
		}
		psp->dos_major_version = dos_major_version;
		psp->dos_minor_version = dos_minor_version;
	} else {
		psp_t *parent_psp = (psp_t *)(mem + (parent_seg << 4));
		memcpy(psp->file_table, parent_psp->file_table, 20);
		psp->interim_console_flag = parent_psp->interim_console_flag;
		psp->dos_major_version = parent_psp->dos_major_version;
		psp->dos_minor_version = parent_psp->dos_minor_version;
	}
	psp->env_seg = env_seg;
	psp->stack.w.l = CPU_SP;
	psp->stack.w.h = CPU_SS;
	psp->file_table_size = 20;
	psp->file_table_ptr.w.l = 0x18;
	psp->file_table_ptr.w.h = psp_seg;
	psp->service[0] = 0xcd;
	psp->service[1] = 0x21;
	psp->service[2] = 0xcb;
	return(psp);
}

void msdos_psp_set_file_table(int fd, UINT8 value, int psp_seg)
{
	if(psp_seg) {
		if(fd < 20) {
			psp_t *psp = (psp_t *)(mem + (psp_seg << 4));
			psp->file_table[fd] = value;
		} else {
			process_t *process = msdos_process_info_get(psp_seg, false);
			if(process && fd < process->max_files) {
				process->file_table[fd - 20] = value;
			}
		}
	}
}

int msdos_psp_get_file_table(int fd, int psp_seg)
{
	if(psp_seg) {
		if(fd < 20) {
			psp_t *psp = (psp_t *)(mem + (psp_seg << 4));
			fd = psp->file_table[fd];
		} else {
			process_t *process = msdos_process_info_get(psp_seg, false);
			if(process && fd < process->max_files) {
				fd = process->file_table[fd - 20];
			}
		}
	}
	return fd;
}

#define OPEN_STDOUT() { \
	if(fstdout == NULL) { \
		if(pipe_stdout_path[0] != '\0' && !msdos_is_device_path(pipe_stdout_path)) { \
			fstdout = my_fopen(pipe_stdout_path, append_stdout ? "a" : "w"); \
		} \
	} \
}
#define CLOSE_STDOUT() { \
	if(fstdout != NULL) { \
		fclose(fstdout); \
		fstdout = NULL; \
	} \
}
#define OPEN_STDERR() { \
	if(fstderr == NULL) { \
		if(pipe_stderr_path[0] != '\0' && !msdos_is_device_path(pipe_stderr_path)) { \
			fstderr = my_fopen(pipe_stderr_path, append_stderr ? "a" : "w"); \
		} \
	} \
}
#define CLOSE_STDERR() { \
	if(fstderr != NULL) { \
		fclose(fstderr); \
		fstderr = NULL; \
	} \
}

void msdos_internal_command_chdrv(psp_t *parent_psp, char *command, const char *pipe_stdout_path, bool append_stdout, const char *pipe_stderr_path, bool append_stderr)
{
	FILE *fstdout = NULL;
	FILE *fstderr = NULL;
	int drv = command[0] - ((command[0] >= 'a' && command[0] <= 'z') ? 'a' : 'A');
	
	if(_chdrive(drv + 1) == 0) {
		msdos_cds_update(drv);
		msdos_sda_update(current_psp);
		retval = 0x00;
	} else {
		retval = 0x0f;
		OPEN_STDERR();
		msdos_printf(fstderr, "%s\n", msdos_standard_error_message(retval));
		CLOSE_STDERR();
	}
}

void msdos_internal_command_chdir(psp_t *parent_psp, char *opt, const char *pipe_stdout_path, bool append_stdout, const char *pipe_stderr_path, bool append_stderr)
{
	FILE *fstdout = NULL;
	FILE *fstderr = NULL;
	char path[MAX_PATH];
	
	if(_stricmp(opt, "/?") == 0) {
		USHORT lang = get_message_lang();
		OPEN_STDOUT();
		if(lang == LANG_FRENCH) {
			msdos_printf(fstdout, (const char*)help_chdir_french);
		} else if(lang == LANG_GERMAN) {
			msdos_printf(fstdout, (const char*)help_chdir_german);
		} else if(lang == LANG_ITALIAN) {
			msdos_printf(fstdout, (const char*)help_chdir_italian);
		} else if(lang == LANG_DUTCH) {
			msdos_printf(fstdout, (const char*)help_chdir_dutch);
		} else if(lang == LANG_DANISH) {
			msdos_printf(fstdout, (const char*)help_chdir_danish);
		} else if(lang == LANG_SWEDISH) {
			msdos_printf(fstdout, (const char*)help_chdir_swedish);
		} else if(lang == LANG_FINNISH) {
			msdos_printf(fstdout, (const char*)help_chdir_finnish);
		} else if(lang == LANG_RUSSIAN) {
			msdos_printf(fstdout, (const char*)help_chdir_russian);
		} else if(lang == LANG_SPANISH) {
			msdos_printf(fstdout, (const char*)help_chdir_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			msdos_printf(fstdout, (const char*)help_chdir_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			msdos_printf(fstdout, (const char*)help_chdir_brazilian);
		} else if(lang == LANG_JAPANESE) {
			msdos_printf(fstdout, (const char*)help_chdir_japanese);
		} else if(lang == LANG_KOREAN) {
			msdos_printf(fstdout, (const char*)help_chdir_korean);
		} else if(lang == LANG_CHINESE) {
			msdos_printf(fstdout, (const char*)help_chdir_chinese);
		} else if(lang == LANG_TAIWANESE) {
			msdos_printf(fstdout, (const char*)help_chdir_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			msdos_printf(fstdout, taiwanese_from_big5_to_ibm5550((const char*)help_chdir_taiwanese));
		} else {
			msdos_printf(fstdout,
			"Displays the name of or changes the current directory.\r\n"
			"\r\n"
			"CHDIR [drive:][path]\r\n"
			"CHDIR[..]\r\n"
			"CD [drive:][path]\r\n"
			"CD[..]\r\n"
			"\r\n"
			"  ..   Specifies that you want to change to the parent directory.\r\n"
			"\r\n"
			"Type CD drive: to display the current directory in the specified drive.\r\n"
			"Type CD without parameters to display the current drive and directory.\r\n"
			);
		}
		CLOSE_STDOUT();
		retval = 0x00;
	} else if(opt[0] == '\0') {
		if(my_getcwd(path, MAX_PATH) != NULL) {
			OPEN_STDOUT();
			msdos_printf(fstdout, "%s\n", path);
			CLOSE_STDOUT();
			retval = 0x00;
		} else {
			retval = 0x0f;
			OPEN_STDERR();
			msdos_printf(fstderr, "%s\n", msdos_standard_error_message(retval));
			CLOSE_STDERR();
		}
	} else if(((opt[0] >= 'a' && opt[0] <= 'z') || (opt[0] >= 'A' && opt[0] <= 'Z')) && opt[1] == ':' && opt[2] == '\0') {
		int drv = opt[0] - ((opt[0] >= 'a' && opt[0] <= 'z') ? 'a' : 'A');
		if(my_getdcwd(drv + 1, path, MAX_PATH) != NULL) {
			OPEN_STDOUT();
			msdos_printf(fstdout, "%s\n", path);
			CLOSE_STDOUT();
			retval = 0x00;
		} else {
			retval = 0x0f;
			OPEN_STDERR();
			msdos_printf(fstderr, "%s\n", msdos_standard_error_message(retval));
			CLOSE_STDERR();
		}
	} else {
		if(my_chdir(opt) == 0) {
			int drv = _getdrive() - 1;
			if(opt[1] == ':') {
				if(opt[0] >= 'A' && opt[0] <= 'Z') {
					drv = opt[0] - 'A';
				} else if(opt[0] >= 'a' && opt[0] <= 'z') {
					drv = opt[0] - 'a';
				}
			}
			msdos_cds_update(drv);
			retval = 0x00;
		} else {
			retval = 0x03;
			OPEN_STDERR();
			msdos_printf(fstderr, "%s\n", msdos_standard_error_message(retval));
			CLOSE_STDERR();
		}
	}
}

void msdos_internal_command_path(psp_t *parent_psp, char *opt, const char *pipe_stdout_path, bool append_stdout, const char *pipe_stderr_path, bool append_stderr)
{
	FILE *fstdout = NULL;
	FILE *fstderr = NULL;
	
	if(_stricmp(opt, "/?") == 0) {
		USHORT lang = get_message_lang();
		OPEN_STDOUT();
		if(lang == LANG_FRENCH) {
			msdos_printf(fstdout, (const char*)help_path_french);
		} else if(lang == LANG_GERMAN) {
			msdos_printf(fstdout, (const char*)help_path_german);
		} else if(lang == LANG_ITALIAN) {
			msdos_printf(fstdout, (const char*)help_path_italian);
		} else if(lang == LANG_DUTCH) {
			msdos_printf(fstdout, (const char*)help_path_dutch);
		} else if(lang == LANG_DANISH) {
			msdos_printf(fstdout, (const char*)help_path_danish);
		} else if(lang == LANG_SWEDISH) {
			msdos_printf(fstdout, (const char*)help_path_swedish);
		} else if(lang == LANG_FINNISH) {
			msdos_printf(fstdout, (const char*)help_path_finnish);
		} else if(lang == LANG_RUSSIAN) {
			msdos_printf(fstdout, (const char*)help_path_russian);
		} else if(lang == LANG_SPANISH) {
			msdos_printf(fstdout, (const char*)help_path_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			msdos_printf(fstdout, (const char*)help_path_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			msdos_printf(fstdout, (const char*)help_path_brazilian);
		} else if(lang == LANG_JAPANESE) {
			msdos_printf(fstdout, (const char*)help_path_japanese);
		} else if(lang == LANG_KOREAN) {
			msdos_printf(fstdout, (const char*)help_path_korean);
		} else if(lang == LANG_CHINESE) {
			msdos_printf(fstdout, (const char*)help_path_chinese);
		} else if(lang == LANG_TAIWANESE) {
			msdos_printf(fstdout, (const char*)help_path_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			msdos_printf(fstdout, taiwanese_from_big5_to_ibm5550((const char*)help_path_taiwanese));
		} else {
			msdos_printf(fstdout,
			"Displays or sets a search path for executable files.\r\n"
			"\r\n"
			"PATH [[drive:]path[;...]]\r\n"
			"PATH ;\r\n"
			"\r\n"
			"Type PATH ; to clear all search-path settings and direct MS-DOS to search\r\n"
			"only in the current directory.\r\n"
			"Type PATH without parameters to display the current path.\r\n"
			);
		}
		CLOSE_STDOUT();
	} else if(opt[0] == '\0') {
		const char *env = msdos_env_get(parent_psp->env_seg, "PATH");
		if(env != NULL) {
			OPEN_STDOUT();
			msdos_printf(fstdout, "PATH=%s\n", env);
			CLOSE_STDOUT();
		}
	} else if(_stricmp(opt, ";") == 0) {
		msdos_env_set(parent_psp->env_seg, "PATH", "");
	} else {
		int s = 0, d = 0;
		while(s < strlen(opt)) {
			if(_strnicmp(&opt[s], "%PATH%", 6) == 0) {
				const char *env = msdos_env_get(parent_psp->env_seg, "PATH");
				if(env != NULL) {
					my_strcpy_s((char *)&file_buffer[d], sizeof(file_buffer) - d, env);
					d += (int)strlen(env);
				}
				s += 6;
			} else if(d > 0 && file_buffer[d - 1] == ';' && opt[s] == ';') {
				s++; // skip
			} else {
				file_buffer[d++] = opt[s++];
			}
			file_buffer[d] = '\0';
		}
		const char *short_path = msdos_get_multiple_short_path((const char *)file_buffer);
		if(short_path != NULL) {
			msdos_env_set(parent_psp->env_seg, "PATH", short_path);
		}
	}
	retval = 0x00;
}

void msdos_internal_command_set(psp_t *parent_psp, char *opt, const char *pipe_stdout_path, bool append_stdout, const char *pipe_stderr_path, bool append_stderr)
{
	FILE *fstdout = NULL;
	FILE *fstderr = NULL;
	
	if(_stricmp(opt, "/?") == 0) {
		USHORT lang = get_message_lang();
		OPEN_STDOUT();
		if(lang == LANG_FRENCH) {
			msdos_printf(fstdout, (const char*)help_set_french);
		} else if(lang == LANG_GERMAN) {
			msdos_printf(fstdout, (const char*)help_set_german);
		} else if(lang == LANG_ITALIAN) {
			msdos_printf(fstdout, (const char*)help_set_italian);
		} else if(lang == LANG_DUTCH) {
			msdos_printf(fstdout, (const char*)help_set_dutch);
		} else if(lang == LANG_DANISH) {
			msdos_printf(fstdout, (const char*)help_set_danish);
		} else if(lang == LANG_SWEDISH) {
			msdos_printf(fstdout, (const char*)help_set_swedish);
		} else if(lang == LANG_FINNISH) {
			msdos_printf(fstdout, (const char*)help_set_finnish);
		} else if(lang == LANG_RUSSIAN) {
			msdos_printf(fstdout, (const char*)help_set_russian);
		} else if(lang == LANG_SPANISH) {
			msdos_printf(fstdout, (const char*)help_set_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			msdos_printf(fstdout, (const char*)help_set_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			msdos_printf(fstdout, (const char*)help_set_brazilian);
		} else if(lang == LANG_JAPANESE) {
			msdos_printf(fstdout, (const char*)help_set_japanese);
		} else if(lang == LANG_KOREAN) {
			msdos_printf(fstdout, (const char*)help_set_korean);
		} else if(lang == LANG_CHINESE) {
			msdos_printf(fstdout, (const char*)help_set_chinese);
		} else if(lang == LANG_TAIWANESE) {
			msdos_printf(fstdout, (const char*)help_set_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			msdos_printf(fstdout, taiwanese_from_big5_to_ibm5550((const char*)help_set_taiwanese));
		} else {
			msdos_printf(fstdout,
			"Displays, sets, or removes MS-DOS environment variables.\r\n"
			"\r\n"
			"SET [variable=[string]]\r\n"
			"\r\n"
			"  variable  Specifies the environment-variable name.\r\n"
			"  string    Specifies a series of characters to assign to the variable.\r\n"
			"\r\n"
			"Type SET without parameters to display the current environment variables.\r\n"
			);
		}
		CLOSE_STDOUT();
	} else if(opt[0] == '\0') {
		const char *env = (const char *)(mem + (parent_psp->env_seg << 4));
		OPEN_STDOUT();
		while(*env != '\0') {
			msdos_printf(fstdout, "%s\n", env);
			env += strlen(env) + 1;
		}
		CLOSE_STDOUT();
	} else if(my_strchr(opt, '=') == NULL) {
		// NOTE: this is Windows NT specific
		const char *env = msdos_env_get(parent_psp->env_seg, opt);
		if(env != NULL) {
			msdos_strupr(opt);
			OPEN_STDOUT();
			msdos_printf(fstdout, "%s=%s\n", opt, env);
			CLOSE_STDOUT();
		}
	} else {
		char *nam = my_strtok(opt, "=");
		char *val = opt + strlen(nam) + 1;
		msdos_strupr(nam);
		msdos_env_set(parent_psp->env_seg, nam, val);
	}
	retval = 0x00;
}

void msdos_internal_command_truename(psp_t *parent_psp, char *opt, const char *pipe_stdout_path, bool append_stdout, const char *pipe_stderr_path, bool append_stderr)
{
	FILE *fstdout = NULL;
	FILE *fstderr = NULL;
	char path[MAX_PATH];
	
	if(_stricmp(opt, "/?") == 0) {
		USHORT lang = get_message_lang();
		OPEN_STDOUT();
		if(lang == LANG_FRENCH) {
			msdos_printf(fstdout, (const char*)help_truename_french);
		} else if(lang == LANG_GERMAN) {
			msdos_printf(fstdout, (const char*)help_truename_german);
		} else if(lang == LANG_ITALIAN) {
			msdos_printf(fstdout, (const char*)help_truename_italian);
		} else if(lang == LANG_DUTCH) {
			msdos_printf(fstdout, (const char*)help_truename_dutch);
		} else if(lang == LANG_DANISH) {
			msdos_printf(fstdout, (const char*)help_truename_danish);
		} else if(lang == LANG_SWEDISH) {
			msdos_printf(fstdout, (const char*)help_truename_swedish);
		} else if(lang == LANG_FINNISH) {
			msdos_printf(fstdout, (const char*)help_truename_finnish);
		} else if(lang == LANG_RUSSIAN) {
			msdos_printf(fstdout, (const char*)help_truename_russian);
		} else if(lang == LANG_SPANISH) {
			msdos_printf(fstdout, (const char*)help_truename_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			msdos_printf(fstdout, (const char*)help_truename_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			msdos_printf(fstdout, (const char*)help_truename_brazilian);
		} else if(lang == LANG_JAPANESE) {
			msdos_printf(fstdout, (const char*)help_truename_japanese);
		} else if(lang == LANG_KOREAN) {
			msdos_printf(fstdout, (const char*)help_truename_korean);
		} else if(lang == LANG_CHINESE) {
			msdos_printf(fstdout, (const char*)help_truename_chinese);
		} else if(lang == LANG_TAIWANESE) {
			msdos_printf(fstdout, (const char*)help_truename_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			msdos_printf(fstdout, taiwanese_from_big5_to_ibm5550((const char*)help_truename_taiwanese));
		} else {
			msdos_printf(fstdout,
			"Returns a fully qualified filename.\r\n"
			"\r\n"
			"TRUENAME [drive:][path]filename\r\n"
			);
		}
		CLOSE_STDOUT();
		retval = 0x00;
	} else if(opt[0] == '\0') {
		if(my_getcwd(path, MAX_PATH) != NULL) {
			OPEN_STDOUT();
			msdos_printf(fstdout, "%s\n", msdos_short_full_path(path));
			CLOSE_STDOUT();
			retval = 0x00;
		} else {
			retval = 0x0f;
			OPEN_STDERR();
			msdos_printf(fstderr, "%s\n", msdos_standard_error_message(retval));
			CLOSE_STDERR();
		}
	} else {
		OPEN_STDOUT();
		msdos_printf(fstdout, "%s\n", msdos_short_full_path(opt));
		CLOSE_STDOUT();
		retval = 0x00;
	}
}

void msdos_internal_command_type(psp_t *parent_psp, char *opt, const char *pipe_stdout_path, bool append_stdout, const char *pipe_stderr_path, bool append_stderr)
{
	FILE *fstdout = NULL;
	FILE *fstderr = NULL;
	
	if(_stricmp(opt, "/?") == 0) {
		USHORT lang = get_message_lang();
		OPEN_STDOUT();
		if(lang == LANG_FRENCH) {
			msdos_printf(fstdout, (const char*)help_type_french);
		} else if(lang == LANG_GERMAN) {
			msdos_printf(fstdout, (const char*)help_type_german);
		} else if(lang == LANG_ITALIAN) {
			msdos_printf(fstdout, (const char*)help_type_italian);
		} else if(lang == LANG_DUTCH) {
			msdos_printf(fstdout, (const char*)help_type_dutch);
		} else if(lang == LANG_DANISH) {
			msdos_printf(fstdout, (const char*)help_type_danish);
		} else if(lang == LANG_SWEDISH) {
			msdos_printf(fstdout, (const char*)help_type_swedish);
		} else if(lang == LANG_FINNISH) {
			msdos_printf(fstdout, (const char*)help_type_finnish);
		} else if(lang == LANG_RUSSIAN) {
			msdos_printf(fstdout, (const char*)help_type_russian);
		} else if(lang == LANG_SPANISH) {
			msdos_printf(fstdout, (const char*)help_type_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			msdos_printf(fstdout, (const char*)help_type_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			msdos_printf(fstdout, (const char*)help_type_brazilian);
		} else if(lang == LANG_JAPANESE) {
			msdos_printf(fstdout, (const char*)help_type_japanese);
		} else if(lang == LANG_KOREAN) {
			msdos_printf(fstdout, (const char*)help_type_korean);
		} else if(lang == LANG_CHINESE) {
			msdos_printf(fstdout, (const char*)help_type_chinese);
		} else if(lang == LANG_TAIWANESE) {
			msdos_printf(fstdout, (const char*)help_type_chinese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			msdos_printf(fstdout, taiwanese_from_big5_to_ibm5550((const char*)help_type_chinese));
		} else {
			msdos_printf(fstdout,
			"Displays the contents of text files.\r\n"
			"\r\n"
			"TYPE [drive:][path]filename\r\n"
			);
		}
		CLOSE_STDOUT();
		retval = 0x00;
	} else if(opt[0] == '\0') {
		retval = 0x01;
		OPEN_STDERR();
		msdos_printf(fstderr, "%s\n", msdos_param_error_message(0x02));
		CLOSE_STDERR();
	} else {
		FILE *fp = my_fopen(opt, "rb");
		int val;
		if(fp != NULL) {
			OPEN_STDOUT();
			while((val = fgetc(fp)) != EOF) {
				msdos_printf(fstdout, "%c", val);
			}
			CLOSE_STDOUT();
			fclose(fp);
			retval = 0x00;
		} else {
			retval = 0x02;
			OPEN_STDERR();
			msdos_printf(fstderr, "%s\n", msdos_standard_error_message(retval));
			CLOSE_STDERR();
		}
	}
}

void msdos_internal_command_ver(psp_t *parent_psp, char *opt, const char *pipe_stdout_path, bool append_stdout, const char *pipe_stderr_path, bool append_stderr)
{
	FILE *fstdout = NULL;
	FILE *fstderr = NULL;
	
	if(_stricmp(opt, "/?") == 0) {
		USHORT lang = get_message_lang();
		OPEN_STDOUT();
		if(lang == LANG_FRENCH) {
			msdos_printf(fstdout, (const char*)help_ver_french);
		} else if(lang == LANG_GERMAN) {
			msdos_printf(fstdout, (const char*)help_ver_german);
		} else if(lang == LANG_ITALIAN) {
			msdos_printf(fstdout, (const char*)help_ver_italian);
		} else if(lang == LANG_DUTCH) {
			msdos_printf(fstdout, (const char*)help_ver_dutch);
		} else if(lang == LANG_DANISH) {
			msdos_printf(fstdout, (const char*)help_ver_danish);
		} else if(lang == LANG_SWEDISH) {
			msdos_printf(fstdout, (const char*)help_ver_swedish);
		} else if(lang == LANG_FINNISH) {
			msdos_printf(fstdout, (const char*)help_ver_finnish);
		} else if(lang == LANG_RUSSIAN) {
			msdos_printf(fstdout, (const char*)help_ver_russian);
		} else if(lang == LANG_SPANISH) {
			msdos_printf(fstdout, (const char*)help_ver_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			msdos_printf(fstdout, (const char*)help_ver_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			msdos_printf(fstdout, (const char*)help_ver_brazilian);
		} else if(lang == LANG_JAPANESE) {
			msdos_printf(fstdout, (const char*)help_ver_japanese);
		} else if(lang == LANG_KOREAN) {
			msdos_printf(fstdout, (const char*)help_ver_korean);
		} else if(lang == LANG_CHINESE) {
			msdos_printf(fstdout, (const char*)help_ver_chinese);
		} else if(lang == LANG_TAIWANESE) {
			msdos_printf(fstdout, (const char*)help_ver_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			msdos_printf(fstdout, taiwanese_from_big5_to_ibm5550((const char*)help_ver_taiwanese));
		} else {
			msdos_printf(fstdout,
			"Displays the MS-DOS Version.\r\n"
			"\r\n"
			"VER\r\n"
			);
		}
		CLOSE_STDOUT();
	} else {
		OPEN_STDOUT();
		msdos_printf(fstdout, "MS-DOS Version %d.%2d\n", parent_psp->dos_major_version, parent_psp->dos_minor_version);
		CLOSE_STDOUT();
	}
	retval = 0x00;
}

#undef OPEN_STDOUT
#undef CLOSE_STDOUT
#undef OPEN_STDERR
#undef CLOSE_STDERR

bool msdos_is_dos_program(UINT8 *buf, size_t buf_size, bool *is_win32_pe = NULL, bool *is_win32_cui = NULL)
{
	if(is_win32_pe != NULL) {
		*is_win32_pe = false;
	}
	if(is_win32_cui != NULL) {
		*is_win32_cui = false;
	}
	if(buf_size < 2) {
		return false;
	}
	
	// will be COM file
	UINT16 e_magic = *(UINT16 *)(buf + 0x00);
	
	if(e_magic != IMAGE_DOS_SIGNATURE && e_magic != 0x4d5a) {
		return true;
	}
	if(buf_size < sizeof(IMAGE_DOS_HEADER)) {
		return true;
	}
	
	const IMAGE_DOS_HEADER *dos_hdr = (const IMAGE_DOS_HEADER *)buf;
	if(dos_hdr->e_lfarlc < 0x40) {
		return true;
	}
	UINT32 e_lfanew = dos_hdr->e_lfanew;
	if(e_lfanew < 0x40 || e_lfanew + 4 > buf_size) {
		return true;
	}
	UINT16 sig16 = *(UINT16 *)(buf + e_lfanew);
	UINT32 sig32 = *(UINT32 *)(buf + e_lfanew);
	
	// NE (Win16/OS2 1.x), LE (VxD/DOS4GW linear), LX (OS/2 2.x), W3/W4 (Windows 3.x/9x VMM)
	if(sig16 == 0x454e || sig16 == 0x454c || sig16 == 0x584c || sig16 == 0x3357 || sig16 == 0x3457) {
		return false;
	}
	if(sig32 != IMAGE_NT_SIGNATURE) {
		return true;
	}
	if(e_lfanew + 0x60 > buf_size) {
		return false;
	}
	
	UINT16 machine = *(UINT16 *)(buf + e_lfanew + 0x04);
	UINT16 subsys  = *(UINT16 *)(buf + e_lfanew + 0x5c);
	
	// check if DOS stub contains DOS extender (Phar Lap / WDOSX / HX / DOS4GW)
	if(e_lfanew >= 0x200) {
		static const char *ext_sigs[] = {
			"DOSXNT", "PHARLAP", "DOS/4G", "WDOSX", "PMODE/W", "ZRDX", "CauseWay", "HX"
		};
		for(size_t i = 0x40; i + 8 < e_lfanew; i++) {
			for(int s = 0; s < array_length(ext_sigs); s++) {
				size_t slen = strlen(ext_sigs[s]);
				if(i + slen <= e_lfanew && memcmp(buf + i, ext_sigs[s], slen) == 0) {
					return true;
				}
			}
		}
		UINT32 mz_load_size = (dos_hdr->e_cp > 0) ? (dos_hdr->e_cp * 512) : 0;
		if(mz_load_size >= 0x800) {
			return true;
		}
	}
	
	// check if this is for x86/x64 and also a console application
	if(machine == IMAGE_FILE_MACHINE_I386 || machine == IMAGE_FILE_MACHINE_AMD64) {
		if(is_win32_pe != NULL) {
			*is_win32_pe = true;
		}
		if(is_win32_cui != NULL) {
			*is_win32_cui = (subsys == IMAGE_SUBSYSTEM_WINDOWS_CUI);
		}
	}
	return false;
}

int win32_exec(const char *command, bool is_cui = true,
               const char *stdin_path = NULL,
               const char *stdout_path = NULL, bool append_stdout = false,
               const char *stderr_path = NULL, bool append_stderr = false)
{
	SECURITY_ATTRIBUTES sa = { sizeof(SECURITY_ATTRIBUTES), NULL, TRUE };
	STARTUPINFOA si = {0};
	PROCESS_INFORMATION pi = {0};
	si.cb = sizeof(STARTUPINFOA);
	si.dwFlags = STARTF_USESTDHANDLES;
	
	// more.com will disable paging when stdout is redirected to file, so we need to output to console
	bool is_more = false;
	if(my_strcasestr(command, "MORE") != NULL) {
		char prog[MAX_PATH] = {0};
		const char *ptr = command;
		while(*ptr == ' ' || *ptr == '\t') {
			ptr++;
		}
		if(*ptr == '"') {
			ptr++;
			int i = 0;
			while(*ptr != '\0' && *ptr != '"' && i < MAX_PATH - 1) {
				prog[i++] = *ptr++;
			}
		} else {
			int i = 0;
			while(*ptr != '\0' && *ptr != ' ' && *ptr != '\t' && i < MAX_PATH - 1) {
				prog[i++] = *ptr++;
			}
		}
		const char *name = msdos_file_name(prog);
		if(_stricmp(name, "MORE.COM") == 0 || _stricmp(name, "MORE.EXE") == 0 || _stricmp(name, "MORE") == 0) {
			is_more = true;
		}
	}
	HANDLE hIn  = INVALID_HANDLE_VALUE;
	HANDLE hOut = INVALID_HANDLE_VALUE;
	HANDLE hErr = INVALID_HANDLE_VALUE;
	HANDLE hPipeOutR = INVALID_HANDLE_VALUE;
	HANDLE hPipeOutW = INVALID_HANDLE_VALUE;
	HANDLE hPipeErrR = INVALID_HANDLE_VALUE;
	HANDLE hPipeErrW = INVALID_HANDLE_VALUE;
	
	if(stdin_path != NULL && stdin_path[0] != '\0') {
		const char *in_path = msdos_trimmed_path(stdin_path);
		hIn = MyCreateFileA(in_path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
		if(hIn == INVALID_HANDLE_VALUE) {
			const char *msg = msdos_standard_error_message(msdos_error_code(GetLastError()));
			for(const char *ptr = msg; *ptr != '\0'; ptr++) {
				msdos_putch(*ptr, 0x21, 0x0a);
			}
			msdos_putch('\r', 0x21, 0x0a);
			msdos_putch('\n', 0x21, 0x0a);
			return 1;
		}
	}
	if(stdout_path != NULL && stdout_path[0] != '\0') {
		const char *out_path = msdos_trimmed_path(stdout_path);
		DWORD disp = append_stdout ? OPEN_ALWAYS : CREATE_ALWAYS;
		hOut = MyCreateFileA(out_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, disp, FILE_ATTRIBUTE_NORMAL, NULL);
		if(hOut != INVALID_HANDLE_VALUE && append_stdout) {
			SetFilePointer(hOut, 0, NULL, FILE_END);
		}
	} else if(is_cui && !is_more && CreatePipe(&hPipeOutR, &hPipeOutW, &sa, 0)) {
		SetHandleInformation(hPipeOutR, HANDLE_FLAG_INHERIT, 0);
		hOut = hPipeOutW;
	}
	if(stderr_path != NULL && stderr_path[0] != '\0') {
		const char *err_path = msdos_trimmed_path(stderr_path);
		DWORD disp = append_stderr ? OPEN_ALWAYS : CREATE_ALWAYS;
		hErr = MyCreateFileA(err_path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, disp, FILE_ATTRIBUTE_NORMAL, NULL);
		if(hErr != INVALID_HANDLE_VALUE && append_stderr) {
			SetFilePointer(hErr, 0, NULL, FILE_END);
		}
	} else if(is_cui && !is_more && CreatePipe(&hPipeErrR, &hPipeErrW, &sa, 0)) {
		SetHandleInformation(hPipeErrR, HANDLE_FLAG_INHERIT, 0);
		hErr = hPipeErrW;
	}
	si.hStdInput  = (hIn  != INVALID_HANDLE_VALUE) ? hIn  : hConIn;
	si.hStdOutput = (hOut != INVALID_HANDLE_VALUE) ? hOut : hConOut;
	si.hStdError  = (hErr != INVALID_HANDLE_VALUE) ? hErr : hConOut;
	
	SetHandleInformation(hConIn, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
	SetHandleInformation(hConOut, HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT);
	
	char cmd_buf[2048];
	my_strcpy_s(cmd_buf, sizeof(cmd_buf), command);
	
	DWORD exit_code = 1;
	if(CreateProcessA(NULL, cmd_buf, NULL, NULL, TRUE, 0, NULL, NULL, &si, &pi)) {
		if(hPipeOutW != INVALID_HANDLE_VALUE) {
			CloseHandle(hPipeOutW);
			hPipeOutW = hOut = INVALID_HANDLE_VALUE;
		}
		if(hPipeErrW != INVALID_HANDLE_VALUE) {
			CloseHandle(hPipeErrW);
			hPipeErrW = hErr = INVALID_HANDLE_VALUE;
		}
		HANDLE handles[3];
		DWORD handle_count = 0;
		handles[handle_count++] = pi.hProcess;
		if(hPipeOutR != NULL && hPipeOutR != INVALID_HANDLE_VALUE) {
			handles[handle_count++] = hPipeOutR;
		}
		if(hPipeErrR != NULL && hPipeErrR != INVALID_HANDLE_VALUE) {
			handles[handle_count++] = hPipeErrR;
		}
		bool done = false;
		do {
			DWORD ret = WaitForMultipleObjects(handle_count, handles, FALSE, INFINITE);
			if(ret == WAIT_FAILED || ret == WAIT_OBJECT_0) {
				GetExitCodeProcess(pi.hProcess, &exit_code);
				done = true;
			}
			HANDLE pipes[2] = {hPipeOutR, hPipeErrR};
			for(int pipe_idx = 0; pipe_idx < 2; pipe_idx++) {
				if(pipes[pipe_idx] == NULL || pipes[pipe_idx] == INVALID_HANDLE_VALUE) {
					continue;
				}
				while(1) {
					DWORD bytesavail = 0;
					if(!PeekNamedPipe(pipes[pipe_idx], NULL, 0, NULL, &bytesavail, NULL) || bytesavail == 0) {
						break;
					}
					char buf[1024];
					DWORD bytes = 0;
					if(!ReadFile(pipes[pipe_idx], buf, min((DWORD)sizeof(buf), bytesavail), &bytes, NULL) || bytes == 0) {
						break;
					}
					for(DWORD i = 0; i < bytes; i++) {
						msdos_putch(buf[i], 0x21, 0x02);
					}
				}
			}
		} while(!done);
		CloseHandle(pi.hThread);
		CloseHandle(pi.hProcess);
	}
	if(hIn != NULL && hIn != INVALID_HANDLE_VALUE) {
		CloseHandle(hIn);
	}
	if(hOut != NULL && hOut != INVALID_HANDLE_VALUE) {
		CloseHandle(hOut);
	}
	if(hErr != NULL && hErr != INVALID_HANDLE_VALUE) {
		CloseHandle(hErr);
	}
	if(hPipeOutR != NULL && hPipeOutR != INVALID_HANDLE_VALUE) {
		CloseHandle(hPipeOutR);
	}
	if(hPipeErrR != NULL && hPipeErrR != INVALID_HANDLE_VALUE) {
		CloseHandle(hPipeErrR);
	}
	if(!restore_console_size) {
		CONSOLE_SCREEN_BUFFER_INFO csbi_after;
		if(MyGetConsoleScreenBufferInfo(hConOut, &csbi_after)) {
			scr_top = csbi_after.srWindow.Top;
		}
	}
	pcbios_update_cursor_position();
	cursor_moved = false;
	cursor_moved_by_crtc = false;
	
	return (int)exit_code;
}

char *msdos_find_redir_op(char *str, const char *op)
{
	size_t op_len = strlen(op);
	bool in_quote = false;
	for(char *p = str; *p != '\0'; ) {
		if(*p == '"') {
			in_quote = !in_quote;
			p++;
		} else if(!in_quote && strncmp(p, op, op_len) == 0) {
			if(op[0] >= '0' && op[0] <= '9' && p > str) {
				char prev = *(p - 1);
				if(prev != ' ' && prev != '\t' && prev != '<' && prev != '>' && prev != '|') {
					p++;
					continue;
				}
			}
			return p;
		} else if(msdos_lead_byte_check((UINT8)*p) && *(p + 1) != '\0') {
			p += 2;
		} else {
			p++;
		}
	}
	return NULL;
}

int msdos_process_exec(const char *cmd, param_block_t *param, UINT8 al, bool first_process = false)
{
	// load command file
	int fd = -1;
	int sio_port = 0;
	int lpt_port = 0;
	char path[MAX_PATH], opt[MAX_PATH];
	char tmp[MAX_PATH];
	bool changed = false;
	char pipe_stdin_path[MAX_PATH] = {0};
	char pipe_stdout_path[MAX_PATH] = {0};
	char pipe_stderr_path[MAX_PATH] = {0};
	bool append_stdout = false;
	bool append_stderr = false;
	
	int opt_ofs = (param->cmd_line.w.h << 4) + param->cmd_line.w.l;
	int opt_len = mem[opt_ofs];
	memcpy(opt, mem + opt_ofs + 1, opt_len);
	opt[opt_len] = '\0';
	
	psp_t *parent_psp = (psp_t *)(mem + (current_psp << 4));
	process_t *parent_process = msdos_process_info_get(current_psp, false);
	
	// search command file
	if(_stricmp(cmd, msdos_comspec_value(parent_psp->env_seg)) == 0) {
		// redirect C:\COMMAND.COM to comspec_path
		my_strcpy_s(path, sizeof(path), msdos_comspec_path(parent_psp->env_seg));
	} else if(!msdos_search_command_file(cmd, parent_psp->env_seg, path, first_process)) {
		if(_stricmp(cmd, "COMMAND.COM") == 0 || _stricmp(cmd, "COMMAND") == 0) {
			// COMMAND.COM not found in the path, so open comspec_path
			my_strcpy_s(path, sizeof(path), msdos_comspec_path(parent_psp->env_seg));
		} else {
			return(-1);
		}
	}
	if(check_file_extension(path, ".BAT")) {
		// this is a batch file, so run COMMAND.COM
		if(opt[0] != '\0') {
			my_snprintf(tmp, sizeof(tmp), "/C %s %s", path, opt);
		} else {
			my_snprintf(tmp, sizeof(tmp), "/C %s", path);
		}
		// size of command line buffer in PSP is 128 bytes, and it contains 2 bytes for string length and terminator
		if(strlen(tmp) > 126) {
			if(check_file_extension(cmd, ".BAT")) {
				my_strcpy_s(path, sizeof(path), cmd);
			} else {
				my_snprintf(path, sizeof(path), "%s.BAT", cmd);
			}
			if(opt[0] != '\0') {
				my_snprintf(tmp, sizeof(tmp), "/C %s %s", path, opt);
			} else {
				my_snprintf(tmp, sizeof(tmp), "/C %s", path);
			}
		}
		my_strcpy_s(opt, sizeof(opt), tmp);
		my_strcpy_s(path, sizeof(path), msdos_comspec_path(parent_psp->env_seg));
		changed = true;
	} else if(_stricmp(msdos_file_name(path), "COMMAND.COM") == 0 && al == 0) {
#if 0
		// NOTE:
		// This was added to support starting a program from FILMTN and FM in 10/17/2015,
		// but I am not sure if this is correct and still needed :-(
		if(opt[0] == '\0') {
			// if command line is empty, use command line in parent's DTA
//			process_t *current_process = msdos_process_info_get(current_psp);
			process_t *current_process = NULL;
			for(int i = 0; i < MAX_PROCESS; i++) {
				if(process_table[i].psp == current_psp) {
					current_process = &process_table[i];
					break;
				}
			}
			if(current_process != NULL) {
				opt_ofs = (current_process->dta.w.h << 4) + current_process->dta.w.l;
				opt_len = mem[opt_ofs];
				if(opt_len > 0 && opt_len <= 126) {
					if(mem[opt_ofs + 1 + opt_len] == 0x0d || mem[opt_ofs + 1 + opt_len] == 0x0a) {
						memcpy(opt, mem + opt_ofs + 1, opt_len);
						opt[opt_len] = '\0';
					}
				}
			}
		}
#endif
		char path_tmp[MAX_PATH], opt_tmp[MAX_PATH];
		bool restore = true;
		char command_line[MAX_PATH] = {0};
		char command[MAX_PATH] = {0};
		
		my_strcpy_s(path_tmp, sizeof(path_tmp), path);
		my_strcpy_s(opt_tmp, sizeof(opt_tmp), opt);
		
		// search /C option, and get program and remaining command line
		if((opt_len = (int)strlen(opt)) > 0 && (my_strstr(opt, "/C ") != NULL || my_strstr(opt, "/c ") != NULL)) {
			for(int i = 0; i < opt_len - 3; i++) {
				if(_strnicmp(opt + i, "/C ", 3) != 0) {
					continue;
				}
				for(int j = i + 3; j < opt_len; j++) {
					if(opt[j] == ' ') {
						continue;
					}
					my_strcpy_s(command_line, sizeof(command_line), opt + j);
					
					// split to command and options
					tmp[0] = '\0';
					for(int k = j; k < opt_len; k++) {
						if(opt[k] == ' ' || opt[k] == '/' || opt[k] == '<' || opt[k] == '>' || opt[k] == '|') {
							my_strcpy_s(tmp, sizeof(tmp), opt + k);
							break;
						}
						// for example CD.. and DIR\ should be splitted to command and option
						if((opt[k] == '.' || opt[k] == '\\') && (opt[k + 1] == '.' || opt[k + 1] == '\\' || opt[k + 1] == ' ' || opt[k + 1] == '\0')) {
							my_strcpy_s(tmp, sizeof(tmp), opt + k);
							break;
						}
						my_snprintf(command + (k - j), sizeof(command) - (k - j),"%c", opt[k]);
					}
					opt[0] = '\0';
					for(int k = 0; k < strlen(tmp); k++) {
						if(tmp[k] != ' ') {
							// need space at the beginning of option string
							my_snprintf(opt, sizeof(opt), " %s", tmp + k);
							break;
						}
					}
					my_strcpy_s(tmp, sizeof(tmp), opt);
					
					#define GET_FILE_PATH() { \
						if(*token != '>' && *token != '<') { \
							token++; \
						} \
						token++; \
						if(*token == '>') { \
							token++; \
						} \
						while(*token == ' ' || *token == '\t') { \
							token++; \
						} \
						char *ptr = token; \
						bool in_quote = false; \
						while(*ptr != '\r' && *ptr != '\0') { \
							if(*ptr == '"') { \
								in_quote = !in_quote; \
							} else if(!in_quote && (*ptr == ' ' || *ptr == '\t' || *ptr == '<' || *ptr == '>' || *ptr == '|')) { \
								break; \
							} \
							if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') { \
								ptr += 2; \
							} else { \
								ptr++; \
							} \
						} \
						*ptr = '\0'; \
					}
					char *token;
					
					if((token = msdos_find_redir_op(opt, "0<")) != NULL || (token = msdos_find_redir_op(opt, "<")) != NULL) {
						GET_FILE_PATH();
						my_strcpy_s(pipe_stdin_path, sizeof(pipe_stdin_path), msdos_remove_double_quote(token));
						my_strcpy_s(opt, sizeof(opt), tmp);
					}
					if((token = msdos_find_redir_op(opt, "1>")) != NULL || (token = msdos_find_redir_op(opt, ">")) != NULL) {
						append_stdout = (strncmp(token,  "1>>", 3) == 0 || strncmp(token,  ">>", 2) == 0);
						GET_FILE_PATH();
						my_strcpy_s(pipe_stdout_path, sizeof(pipe_stdout_path), msdos_remove_double_quote(token));
						my_strcpy_s(opt, sizeof(opt), tmp);
					}
					if((token = msdos_find_redir_op(opt, "2>")) != NULL) {
						append_stderr = (strncmp(token,  "2>>", 3) == 0);
						GET_FILE_PATH();
						my_strcpy_s(pipe_stderr_path, sizeof(pipe_stderr_path), msdos_remove_double_quote(token));
						my_strcpy_s(opt, sizeof(opt), tmp);
					}
					#undef GET_FILE_PATH
					
					bool in_quote = false;
					
					for(char *ptr = opt; *ptr != '\0'; ) {
						if(*ptr == '"') {
							in_quote = !in_quote;
							ptr++;
						} else if(!in_quote) {
							if(*ptr == '<' || *ptr == '>' || *ptr == '|') {
								*ptr = '\0';
								break;
							}
							if((*ptr == '0' && *(ptr + 1) == '<') || ((*ptr == '1' || *ptr == '2') && *(ptr + 1) == '>')) {
								if(ptr == opt || *(ptr - 1) == ' ' || *(ptr - 1) == '\t') {
									*ptr = '\0';
									break;
								}
							}
							if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') {
								ptr += 2;
							} else {
								ptr++;
							}
						} else if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') {
							ptr += 2;
						} else {
							ptr++;
						}
					}
					break;
				}
				break;
			}
		}
		if(command[0] != '\0') {
			if(msdos_search_command_file(command, parent_psp->env_seg, path, first_process)) {
				if(check_file_extension(path, ".COM") || check_file_extension(path, ".EXE")) {
					// found target program that is not batch file
					if(my_access(path_tmp, 0) != 0) {
						changed = true;
					}
				}
			} else if(msdos_is_internal_command(command) && !first_process) {
				// this is DOS internal command
				FILE *fstdout = NULL;
				FILE *fstderr = NULL;
				
				// remove space at the beginning of option string
				while(opt[0] == ' ') {
					my_strcpy_s(tmp, sizeof(tmp), opt + 1);
					my_strcpy_s(opt, sizeof(opt), tmp);
				}
				
				// changing drive and current directory in child process seems not to affect to DOS environment
				if(((command[0] >= 'a' && command[0] <= 'z') || (command[0] >= 'A' && command[0] <= 'Z')) && command[1] == ':' && command[2] == '\0') {
					msdos_internal_command_chdrv(parent_psp, command, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
					return(0);
				}
				if(_stricmp(command, "CHDIR") == 0 || _stricmp(command, "CD") == 0) {
					msdos_internal_command_chdir(parent_psp, opt, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
					return(0);
				}
				// want to refer the environments in parent process
				if(_stricmp(command, "PATH") == 0) {
					msdos_internal_command_path(parent_psp, opt, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
					return(0);
				}
				if(_stricmp(command, "SET") == 0) {
					msdos_internal_command_set(parent_psp, opt, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
					return(0);
				}
				if(my_access(path_tmp, 0) != 0) {
					// want to display the short full path name
					if(_stricmp(command, "TRUENAME") == 0) {
						msdos_internal_command_truename(parent_psp, opt, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
						return(0);
					}
					// want to display a text file via INT 29h
					if(_stricmp(command, "TYPE") == 0) {
						msdos_internal_command_type(parent_psp, opt, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
						return(0);
					}
					// want to display the DOS version
					if(_stricmp(command, "VER") == 0) {
						msdos_internal_command_ver(parent_psp, opt, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
						return(0);
					}
					// execute as 32bit command
#ifdef ENABLE_DEBUG_OPEN_FILE
					if(fp_debug_log != NULL) {
						fprintf(fp_debug_log, "system(%s)\n", command_line);
					}
#endif
					retval = system(command_line);
					return(0);
				}
			}
		}
		// restore to run COMMAND.COM normally
		if(!changed) {
			my_strcpy_s(path, sizeof(path), path_tmp);
			my_strcpy_s(opt, sizeof(opt), opt_tmp);
			pipe_stdin_path[0] = pipe_stdout_path[0] = pipe_stderr_path[0] = '\0';
		}
	}
	if(strlen(opt) > 126) {
		// too long command line that cannot be set to PSP
		return(-1);
	}
	
	// load command file
	if(my_access(path, 0) == 0) {
		fd = my_open(path, _O_RDONLY | _O_BINARY);
	}
#ifdef ENABLE_DEBUG_OPEN_FILE
	if(fp_debug_log != NULL) {
		fprintf(fp_debug_log, "process_exec\tfd=%d\tr\t%s\n", fd, path);
	}
#endif
	if(fd == -1) {
		return(-1);
	}
	memset(file_buffer, 0, sizeof(file_buffer));
	size_t length = _read(fd, file_buffer, sizeof(file_buffer));
	_close(fd);
	
	// check if this is Win32 program
	if(!first_process && al == 0) {
		bool is_win32_pe = false;
		bool is_win32_cui = false;
		if(!msdos_is_dos_program(file_buffer, length, &is_win32_pe, &is_win32_cui) && is_win32_pe) {
			char tmp_cmd[MAX_PATH * 2];
			if(opt[0] != '\0') {
				my_snprintf(tmp_cmd, sizeof(tmp_cmd), "\"%s\" %s", path, opt);
			} else {
				my_snprintf(tmp_cmd, sizeof(tmp_cmd), "\"%s\"", path);
			}
#ifdef ENABLE_DEBUG_OPEN_FILE
			if(fp_debug_log != NULL) {
				fprintf(fp_debug_log, "win32_exec(%s)\n", tmp_cmd);
			}
#endif
			retval = win32_exec(tmp_cmd, is_win32_cui, pipe_stdin_path, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
			return(0);
		}
	}
	
	// copy environment
	int umb_linked, env_seg, psp_seg;
	
	if((umb_linked = msdos_mem_get_umb_linked()) != 0) {
		msdos_mem_unlink_umb();
	}
	if((env_seg = msdos_mem_alloc(first_mcb, env_size >> 4)) == -1) {
		if((env_seg = msdos_mem_alloc(UMB_TOP >> 4, env_size >> 4)) == -1) {
			if(umb_linked != 0) {
				msdos_mem_link_umb();
			}
			return(-1);
		}
	}
	if(param->env_seg == 0) {
		memcpy(mem + (env_seg << 4), mem + (parent_psp->env_seg << 4), env_size);
	} else {
		memcpy(mem + (env_seg << 4), mem + (param->env_seg << 4), env_size);
	}
	msdos_env_set_argv(env_seg, msdos_short_full_path(path));
	
	// check exe header
	exe_header_t *header = (exe_header_t *)file_buffer;
	int top_mcb = first_mcb;
	int paragraphs, free_paragraphs = msdos_mem_get_free(first_mcb);
	UINT16 cs, ss, ip, sp;
	int start_seg = 0;
	bool is_exe = false;
	
	if(header->mz == 0x4d5a || header->mz == 0x5a4d) {
		is_exe = true;
		// memory allocation
		int header_size = header->header_size * 16;
		int load_size = (header->pages & 0x7ff) * 512 - header_size;
		if(header_size + load_size < 512) {
			load_size = 512 - header_size;
		}
		paragraphs = (PSP_SIZE + load_size) >> 4;
		if(paragraphs + header->min_alloc > free_paragraphs) {
			top_mcb = UMB_TOP >> 4;
			free_paragraphs = msdos_mem_get_free(top_mcb);
		}
		if(paragraphs + header->min_alloc > free_paragraphs) {
			if(umb_linked != 0) {
				msdos_mem_link_umb();
			}
			msdos_mem_free(env_seg);
			return(-1);
		}
		if(!header->min_alloc && !header->max_alloc) {
			paragraphs = free_paragraphs;
		} else {
			paragraphs += header->max_alloc ? header->max_alloc : header->min_alloc;
			if(paragraphs > free_paragraphs) {
				paragraphs = free_paragraphs;
			}
		}
		if((psp_seg = msdos_mem_alloc(top_mcb, paragraphs)) == -1) {
			if(umb_linked != 0) {
				msdos_mem_link_umb();
			}
			msdos_mem_free(env_seg);
			return(-1);
		}
		if(!header->min_alloc && !header->max_alloc) {
			start_seg = psp_seg + paragraphs - (load_size >> 4);
		} else {
			start_seg = psp_seg + (PSP_SIZE >> 4);
		}
		// relocation
		for(int i = 0; i < header->relocations; i++) {
			int ofs = *(UINT16 *)(file_buffer + header->relocation_table + i * 4 + 0);
			int seg = *(UINT16 *)(file_buffer + header->relocation_table + i * 4 + 2);
			*(UINT16 *)(file_buffer + header_size + (seg << 4) + ofs) += start_seg;
		}
		memcpy(mem + (start_seg << 4), file_buffer + header_size, load_size);
		// segments
		cs = header->init_cs + start_seg;
		ss = header->init_ss + start_seg;
		ip = header->init_ip;
		// DOS starts an EXE with SP = e_sp: programs such as HDPMI size their
		// block from SS:SP, and with SP 2 bytes lower they kept a paragraph
		// too few, so their stack overwrote the MCB after the shrunk block.
		// Only AX=4B01h returns SP - 2, with AX at SS:SP (see below; symdeb).
		sp = header->init_sp;
	} else {
		// memory allocation
		if(free_paragraphs < 0x1000) {
			top_mcb = UMB_TOP >> 4;
			free_paragraphs = msdos_mem_get_free(top_mcb);
		}
		if(free_paragraphs < 0x1000) {
			if(umb_linked != 0) {
				msdos_mem_link_umb();
			}
			msdos_mem_free(env_seg);
			return(-1);
		}
		if((psp_seg = msdos_mem_alloc(top_mcb, free_paragraphs)) == -1) {
			if(umb_linked != 0) {
				msdos_mem_link_umb();
			}
			msdos_mem_free(env_seg);
			return(-1);
		}
		paragraphs = free_paragraphs;
		start_seg = psp_seg + (PSP_SIZE >> 4);
		memcpy(mem + (start_seg << 4), file_buffer, 0x10000 - PSP_SIZE);
		// segments
		cs = ss = psp_seg;
		ip = 0x100;
		sp = 0xfffe;
	}
	if(umb_linked != 0) {
		msdos_mem_link_umb();
	}
	
	// create PSP
	*(UINT16 *)(mem + 4 * 0x22 + 0) = CPU_EIP;
	*(UINT16 *)(mem + 4 * 0x22 + 2) = CPU_CS;
	psp_t *psp = msdos_psp_create(psp_seg, start_seg - (PSP_SIZE >> 4) + paragraphs, current_psp, env_seg);
	
	if(changed) {
		opt_len = (int)strlen(opt);
		memset(psp->buffer, 0, sizeof(psp->buffer));
		psp->buffer[0] = opt_len;
		memcpy(&psp->buffer[1], opt, opt_len);
		psp->buffer[opt_len + 1] = 0x0d;
		
		char argv[2][MAX_PATH];
		int argc = 0;
		fcb_t fcb[2];
		char *token = my_strtok(opt, " ");
		for(; token && argc < 2;) {
			if(strlen(token) != 0) {
				my_strcpy_s(argv[argc++], sizeof(argv[0]), token);
			}
			token = my_strtok(NULL, " ");
		}
		for(int i = 0; i < 2; i++) {
			if(i < argc) {
				msdos_init_fcb_in_psp(&fcb[i], argv[i]);
			} else {
				msdos_init_fcb_in_psp(&fcb[i], NULL);
			}
		}
		memcpy(psp->fcb1, &fcb[0], sizeof(psp->fcb1));
		memcpy(psp->fcb2, &fcb[1], sizeof(psp->fcb2));
	} else {
		memcpy(psp->fcb1, mem + (param->fcb1.w.h << 4) + param->fcb1.w.l, sizeof(psp->fcb1));
		memcpy(psp->fcb2, mem + (param->fcb2.w.h << 4) + param->fcb2.w.l, sizeof(psp->fcb2));
		memcpy(psp->buffer, mem + (param->cmd_line.w.h << 4) + param->cmd_line.w.l, sizeof(psp->buffer));
	}
	
	mcb_t *mcb_env = (mcb_t *)(mem + ((env_seg - 1) << 4));
	mcb_t *mcb_psp = (mcb_t *)(mem + ((psp_seg - 1) << 4));
	mcb_psp->psp = mcb_env->psp = psp_seg;
	
	memset(tmp, 0, sizeof(tmp));
	my_strcpy_s(tmp, sizeof(tmp), msdos_file_name(path));
	
	for(int i = 0; i < 8; i++) {
		if(tmp[i] == '.') {
			mcb_psp->prog_name[i] = '\0';
			break;
		} else if(i < 7 && msdos_lead_byte_check(tmp[i])) {
			mcb_psp->prog_name[i] = tmp[i];
			i++;
			mcb_psp->prog_name[i] = tmp[i];
		} else if(tmp[i] >= 'a' && tmp[i] <= 'z') {
			mcb_psp->prog_name[i] = tmp[i] - 'a' + 'A';
		} else {
			mcb_psp->prog_name[i] = tmp[i];
		}
	}
	
	// process info
	process_t *process = msdos_process_info_create(psp_seg, path);
	if(parent_process) {
		// NOTE: only the first 20 handles are copied to child processes in DOS 3.3-6.0
		if(process->max_files < parent_process->max_files) {
			process->max_files = parent_process->max_files;
		}
		for(int i = 20; i < parent_process->max_files; i++) {
			process->file_table[i - 20] = parent_process->file_table[i - 20];
		}
	}
	current_psp = psp_seg;
	msdos_sda_update(current_psp);
	
	if(al == 0x00) {
		int_10h_feh_called = int_10h_ffh_called = false;
		
		// pipe
		if(pipe_stdin_path[0] != '\0') {
//			if((fd = my_open(pipe_stdin_path, _O_RDONLY | _O_BINARY)) != -1) {
			if(msdos_is_device_path(pipe_stdin_path)) {
				fd = msdos_open_device(pipe_stdin_path, _O_RDONLY | _O_BINARY, &sio_port, &lpt_port);
			} else {
				fd = my_open(pipe_stdin_path, _O_RDONLY | _O_BINARY);
			}
			if(fd != -1) {
				msdos_file_handler_open(fd, pipe_stdin_path, _isatty(fd), 0, msdos_device_info(pipe_stdin_path), current_psp, sio_port, lpt_port);
				psp->file_table[0] = fd;
				msdos_psp_set_file_table(fd, fd, current_psp);
			}
		}
		if(pipe_stdout_path[0] != '\0') {
			if(!append_stdout && my_access(pipe_stdout_path, 0) == 0) {
				MySetFileAttributesA(pipe_stdout_path, FILE_ATTRIBUTE_NORMAL);
				MyDeleteFileA(pipe_stdout_path);
			}
//			if((fd = my_open(pipe_stdout_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE)) != -1) {
			if(msdos_is_device_path(pipe_stdout_path)) {
				fd = msdos_open_device(pipe_stdout_path, _O_WRONLY | _O_BINARY, &sio_port, &lpt_port);
			} else if(append_stdout) {
				fd = my_open(pipe_stdout_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_APPEND, _S_IREAD | _S_IWRITE);
			} else {
				fd = my_open(pipe_stdout_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE);
			}
			if(fd != -1) {
				msdos_file_handler_open(fd, pipe_stdout_path, _isatty(fd), 1, msdos_device_info(pipe_stdout_path), current_psp, sio_port, lpt_port);
				psp->file_table[1] = fd;
				msdos_psp_set_file_table(fd, fd, current_psp);
			}
		}
		if(pipe_stderr_path[0] != '\0') {
			if(!append_stderr && my_access(pipe_stderr_path, 0) == 0) {
				MySetFileAttributesA(pipe_stderr_path, FILE_ATTRIBUTE_NORMAL);
				MyDeleteFileA(pipe_stderr_path);
			}
//			if((fd = my_open(pipe_stderr_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE)) != -1) {
			if(msdos_is_device_path(pipe_stderr_path)) {
				fd = msdos_open_device(pipe_stderr_path, _O_WRONLY | _O_BINARY, &sio_port, &lpt_port);
			} else if(append_stderr) {
				fd = my_open(pipe_stderr_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_APPEND, _S_IREAD | _S_IWRITE);
			} else {
				fd = my_open(pipe_stderr_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE);
			}
			if(fd != -1) {
				msdos_file_handler_open(fd, pipe_stderr_path, _isatty(fd), 1, msdos_device_info(pipe_stderr_path), current_psp, sio_port, lpt_port);
				psp->file_table[2] = fd;
				msdos_psp_set_file_table(fd, fd, current_psp);
			}
		}
		
		// registers and segments
		CPU_AX = CPU_BX = 0x00;
		CPU_CX = 0xff;
		CPU_DX = psp_seg;
		CPU_SI = ip;
		CPU_DI = sp;
		CPU_SP = sp;
		CPU_LOAD_SREG(CPU_DS_INDEX, psp_seg);
		CPU_LOAD_SREG(CPU_ES_INDEX, psp_seg);
		CPU_LOAD_SREG(CPU_SS_INDEX, ss);
		
		if(!is_exe) {
			*(UINT16 *)(mem + (ss << 4) + sp) = 0;
		}
		CPU_JMP_FAR(cs, ip);
		
		char module_path[MAX_PATH];
		my_strcpy_s(module_path, sizeof(module_path), process->module_path);
		char *slash = my_strrchr(module_path, '\\');
		if(slash) {
			my_strupr(slash + 1);
		} else {
			my_strupr(module_path);
		}
		MySetConsoleTitleA(title ? title : process->module_path);
		
#ifdef SUPPORT_VDD
		for(int i = 0; i < 5; i++) {
			if(vdd_modules[i].hvdd && vdd_modules[i].ucr_Handler) {
				vdd_modules[i].ucr_Handler(psp_seg);
			}
		}
#endif
	} else if(al == 0x01) {
		// copy ss:sp and cs:ip to param block
		if(is_exe) {
			sp -= 2;
		}
		param->sp = sp;
		param->ss = ss;
		param->ip = ip;
		param->cs = cs;
		
		// the AX value to be passed to the child program is put on top of the child's stack
		*(UINT16 *)(mem + (ss << 4) + sp) = CPU_AX;
	}
	return(0);
}

void msdos_process_terminate(int psp_seg, int ret, int mem_free)
{
	retval = ret;
	
	psp_t *psp = (psp_t *)(mem + (psp_seg << 4));
	
	if(psp->parent_psp == 0 || psp->int_22h.dw == 0) {
		// jump to ffff:0000 to exit MS-DOS Player if int 22h address is null
		// this situation may occur if the current psp address was changed
		// but int 22h address in the new psp may not have been set
		psp->int_22h.w.l = 0x0000;
		psp->int_22h.w.h = 0xffff;
	}
	*(UINT32 *)(mem + 4 * 0x22) = psp->int_22h.dw;
	*(UINT32 *)(mem + 4 * 0x23) = psp->int_23h.dw;
	*(UINT32 *)(mem + 4 * 0x24) = psp->int_24h.dw;
	
	CPU_LOAD_SREG(CPU_SS_INDEX, psp->stack.w.h);
	CPU_SP = psp->stack.w.l;
	CPU_JMP_FAR(psp->int_22h.w.h, psp->int_22h.w.l);
	
//	process_t *current_process = msdos_process_info_get(psp_seg);
	process_t *current_process = NULL;
	for(int i = 0; i < MAX_PROCESS; i++) {
		if(process_table[i].psp == psp_seg) {
			current_process = &process_table[i];
			break;
		}
	}
	if(current_process == NULL) {
		throw(0x1f); // general failure
	}
	// The process made a PSP of its own children current (int 21h AH=50h:
	// its entry followed) and ends that one: as in DOS only that PSP ends,
	// and the process goes on at the PSP's int 22h address.  Borland's DPMI
	// host does this: TLINK 5.x makes DPMILOAD's resident PSP current, ends
	// it with AH=4Ch, and then ends itself.
	bool switched = (current_process->own_psp != 0 && current_process->own_psp != psp_seg && psp->parent_psp == current_process->own_psp);
#ifdef ENABLE_DEBUG_OPEN_FILE
	if(fp_debug_log != NULL) {
		fprintf(fp_debug_log, "process_terminate\tretval=%d\t%s%s\n", ret, current_process->module_path, switched ? "\t(switched psp)" : ""));
	}
#endif
	if(!switched) {
		int_10h_feh_called = current_process->parent_int_10h_feh_called;
		int_10h_ffh_called = current_process->parent_int_10h_ffh_called;
		if(current_process->called_by_int2eh) {
			CPU_AX = ret;
		}
		CPU_LOAD_SREG(CPU_DS_INDEX, current_process->parent_ds);
		CPU_LOAD_SREG(CPU_ES_INDEX, current_process->parent_es);
		CPU_BP = current_process->parent_bp;
		CPU_SI = current_process->parent_si;
		CPU_DI = current_process->parent_di;
	}
	if(mem_free) {
		int mcb_seg, umb_linked;
		int prev_seg1 = -1, prev_seg2 = -1;
		if((umb_linked = msdos_mem_get_umb_linked()) != 0) {
			msdos_mem_unlink_umb();
		}
		while((mcb_seg = msdos_mem_get_last_mcb(first_mcb, psp_seg)) != -1 && prev_seg1 != mcb_seg) {
			prev_seg1 = mcb_seg;
			msdos_mem_free(mcb_seg + 1);
		}
		while((mcb_seg = msdos_mem_get_last_mcb(UMB_TOP >> 4, psp_seg)) != -1 && prev_seg2 != mcb_seg) {
			prev_seg2 = mcb_seg;
			msdos_mem_free(mcb_seg + 1);
		}
		if(umb_linked != 0) {
			msdos_mem_link_umb();
		}
		
		for(int i = 0; i < MAX_FILES; i++) {
			if(file_handler[i].valid && file_handler[i].psp == psp_seg) {
				if(!msdos_file_handler_close(i)) {
					_close(i);
				}
				msdos_psp_set_file_table(i, 0x0ff, psp_seg); // FIXME: consider duplicated file handles
			}
		}
		for(int i = 0; i < MAX_FILE_LOCKS; i++) {
			if(file_locks[i].used && file_locks[i].psp == psp_seg) {
				HANDLE hFile = (HANDLE)_get_osfhandle(file_locks[i].fd);
				if(hFile != INVALID_HANDLE_VALUE) {
					UnlockFile(hFile, file_locks[i].offset, 0, file_locks[i].length, 0);
				}
				file_locks[i].used = false;
			}
		}
		msdos_dta_info_free(psp_seg);
	}
	msdos_stdio_reopen();
	
#if defined(HAS_I286) || defined(HAS_I386)
	bool dpmi_host_done = (dpmi_host_psp != 0 && psp_seg == dpmi_host_psp);
#endif
	
	if(switched) {
		current_process->psp = current_process->own_psp;
	} else if(current_psp != psp->parent_psp) {
		memset(current_process, 0, sizeof(process_t));
	}
	current_psp = psp->parent_psp;
	msdos_sda_update(current_psp);
	
#ifdef SUPPORT_VDD
	for(int i = 0; i < 5; i++) {
		if(vdd_modules[i].hvdd && vdd_modules[i].uterm_Handler) {
			vdd_modules[i].uterm_Handler(psp_seg);
		}
	}
#endif
	if((current_process = msdos_process_info_get(current_psp, false)) != NULL) {
		char module_path[MAX_PATH];
		my_strcpy_s(module_path, sizeof(module_path), current_process->module_path);
		char *slash = my_strrchr(module_path, '\\');
		if(slash) {
			my_strupr(slash + 1);
		} else {
			my_strupr(module_path);
		}
		MySetConsoleTitleA(module_path);
	}
#if defined(HAS_I286) || defined(HAS_I386)
	if(dpmi_host_done) {
		msdos_start_dpmi_command(ret);
	}
#endif
}

// drive

int msdos_drive_param_block_update(int drive_num, UINT16 *seg, UINT16 *ofs, int force_update)
{
	if(!(drive_num >= 0 && drive_num < 26)) {
		return(0);
	}
	pcbios_update_drive_param(drive_num, force_update);
	
	drive_param_t *drive_param = &drive_params[drive_num];
	*seg = DPB_TOP >> 4;
	*ofs = (UINT16)(sizeof(dpb_t) * drive_num);
	dpb_t *dpb = (dpb_t *)(mem + (*seg << 4) + *ofs);
	
	memset(dpb, 0, sizeof(dpb_t));
	
	dpb->drive_num = drive_num;
	dpb->unit_num = drive_num;
	
	if(drive_param->valid) {
		DISK_GEOMETRY *geo = &drive_param->geometry;
		
		dpb->bytes_per_sector = (UINT16)geo->BytesPerSector;
		dpb->highest_sector_num = (UINT8)(geo->SectorsPerTrack - 1);
		dpb->highest_cluster_num = (UINT16)min(geo->TracksPerCylinder * geo->Cylinders.QuadPart + 1, 0xfff5);
		dpb->maximum_cluster_num = (UINT32)(geo->TracksPerCylinder * geo->Cylinders.QuadPart + 1);
		switch(geo->MediaType) {
		case F5_320_512:	// floppy, double-sided, 8 sectors per track (320K)
			dpb->media_type = 0xff;
			break;
		case F5_160_512:	// floppy, single-sided, 8 sectors per track (160K)
			dpb->media_type = 0xfe;
			break;
		case F5_360_512:	// floppy, double-sided, 9 sectors per track (360K)
			dpb->media_type = 0xfd;
			break;
		case F5_180_512:	// floppy, single-sided, 9 sectors per track (180K)
			dpb->media_type = 0xfc;
			break;
		case F5_1Pt2_512:	// floppy, double-sided, 15 sectors per track (1.2M)
		case F3_1Pt2_512:
		case F3_720_512:	// floppy, double-sided, 9 sectors per track (720K,3.5")
		case F5_720_512:
			dpb->media_type = 0xf9;
			break;
		case FixedMedia:	// hard disk
		case RemovableMedia:
		case Unknown:
			dpb->media_type = 0xf8;
			break;
		default:
			dpb->media_type = 0xf0;
			break;
		}
	}
	dpb->next_dpb_ofs = (drive_num == 25) ? 0xffff : *ofs + sizeof(dpb_t);
	dpb->next_dpb_seg = (drive_num == 25) ? 0xffff : *seg;
	dpb->info_sector = 0xffff;
	dpb->backup_boot_sector = 0xffff;
	dpb->free_clusters = 0xffff;
	dpb->free_search_cluster = 0xffffffff;
	
	return(drive_param->valid);
}

// PC BIOS

void prepare_service_loop()
{
	CPU_AX_in_service = CPU_AX;
	CPU_CX_in_service = CPU_CX;
	CPU_DX_in_service = CPU_DX;
	CPU_DS_BASE_in_service = CPU_DS_BASE;
}

void cleanup_service_loop()
{
	CPU_AX = CPU_AX_in_service;
//	CPU_CX = CPU_CX_in_service;
//	CPU_DX = CPU_DX_in_service;
//	CPU_DS_BASE = CPU_DS_BASE_in_service;
}

void start_service_loop(LPTHREAD_START_ROUTINE lpStartAddress)
{
	// dummy loop to wait BIOS/DOS service is done is at DUMMY_TOP + DUMMY_WAIT_SERVICE
	if(CPU_S_FLAG) {
		CPU_SET_S_FLAG(0);
		mem[DUMMY_TOP + DUMMY_WAIT_SERVICE + 2] = 0x79;	// jns -4
	} else {
		CPU_SET_S_FLAG(1);
		mem[DUMMY_TOP + DUMMY_WAIT_SERVICE + 2] = 0x78;	// js -4
	}
	UINT16 tmp_cs = CPU_CS;
	UINT32 tmp_eip = CPU_EIP;
	
	prepare_service_loop();
	
	CPU_CALL_FAR(DUMMY_TOP >> 4, DUMMY_WAIT_SERVICE);
	in_service = true;
	service_exit = false;
	
	HANDLE hThread = CreateThread(NULL, 0, lpStartAddress, NULL, 0, NULL);
	if(hThread != NULL) {
		CloseHandle(hThread);
	} else {
		lpStartAddress(NULL);
	}
	
	// run cpu until dummy loop routine is done
	while(!msdos_exit && !(tmp_cs == CPU_CS && tmp_eip == CPU_EIP)) {
		try {
			hardware_run_cpu();
		} catch(...) {
		}
	}
	cleanup_service_loop();
}

void finish_service_loop()
{
	if(in_service && service_exit) {
		if(CPU_S_FLAG) {
			CPU_SET_S_FLAG(0);
		} else {
			CPU_SET_S_FLAG(1);
		}
		in_service = false;
	} else {
		// CPU must not be suspended so that timer interrupt can be fired
//		InputSleep(10);
		Sleep(0);
	}
}

UINT32 get_ticks_since_midnight()
{
	SYSTEMTIME time;
	MyGetLocalTime(&time);
	unsigned __int64 msec = (((unsigned __int64)(time.wHour) * 60 + time.wMinute) * 60 + time.wSecond) * 1000 + time.wMilliseconds;
	unsigned __int64 tick = msec * 0x1800b0 / (24 * 60 * 60 * 1000);
	return (UINT32)tick;
}

void pcbios_update_daily_timer_counter()
{
	UINT32 prev_tick = *(UINT32 *)(mem + 0x46c);
	UINT32 next_tick = get_ticks_since_midnight();
	
	if(prev_tick > next_tick) {
		mem[0x470] = 1;
	}
	*(UINT32 *)(mem + 0x46c) = next_tick;
}

inline void pcbios_irq0()
{
	//++*(UINT32 *)(mem + 0x46c);
	pcbios_update_daily_timer_counter();
}

int pcbios_get_text_vram_address(int page)
{
	if(/*mem[0x449] == 0x03 || */mem[0x449] == 0x70 || mem[0x449] == 0x71 || mem[0x449] == 0x73) {
		return TEXT_VRAM_TOP;
	} else if(mem[0x449] == 0x07) {
		return MDA_VRAM_TOP;
	} else {
		return TEXT_VRAM_TOP + VIDEO_REGEN * (page % vram_pages);
	}
}

int pcbios_get_shadow_buffer_address(int page)
{
	if(!int_10h_feh_called) {
		return pcbios_get_text_vram_address(page);
	} else if(/*mem[0x449] == 0x03 || */mem[0x449] == 0x70 || mem[0x449] == 0x71 || mem[0x449] == 0x73) {
		return SHADOW_BUF_TOP;
	} else {
		return SHADOW_BUF_TOP + VIDEO_REGEN * (page % vram_pages);
	}
}

int pcbios_get_shadow_buffer_address(int page, int x, int y)
{
	return pcbios_get_shadow_buffer_address(page) + (x + y * scr_width) * 2;
}

bool pcbios_set_font_size(int width, int height)
{
	if(set_console_font_size(width, height)) {
		*(UINT16 *)(mem + 0x485) = height;
		return(true);
	}
	return(false);
}

void pcbios_set_console_size(int width, int height, bool clr_screen)
{
	// clear the existing screen, not just the new one
	int clr_height = max(height, scr_height);
	
	if(scr_width != width || scr_height != height) {
		change_console_size(width, height);
	}
	mem[0x462] = 0;
	*(UINT16 *)(mem + 0x44e) = 0;
	
	text_vram_top_address = pcbios_get_text_vram_address(0);
	text_vram_end_address = text_vram_top_address + width * height * 2;
	shadow_buffer_top_address = pcbios_get_shadow_buffer_address(0);
	shadow_buffer_end_address = shadow_buffer_top_address + width * height * 2;
	cursor_position_address = 0x450 + mem[0x462] * 2;
	
	if(clr_screen) {
		for(int ofs = shadow_buffer_top_address; ofs < shadow_buffer_end_address;) {
			mem[ofs++] = 0x20;
			mem[ofs++] = 0x07;
		}
		enter_vram_lock();
		for(int y = 0; y < clr_height; y++) {
			for(int x = 0; x < scr_width; x++) {
				SCR_BUF(y,x).Char.AsciiChar = ' ';
				SCR_BUF(y,x).Attributes = FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE;
			}
		}
		SMALL_RECT rect;
		SET_RECT(rect, 0, scr_top, scr_width - 1, scr_top + clr_height - 1);
		MyWriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
		vram_length = vram_last_length = 0;
		leave_vram_lock();
	}
	COORD co;
	co.X = 0;
	co.Y = scr_top;
	MySetConsoleCursorPosition(hConOut, co);
	cursor_moved = true;
	cursor_moved_by_crtc = false;
	MySetConsoleTextAttribute(hConOut, FOREGROUND_RED | FOREGROUND_GREEN | FOREGROUND_BLUE);
}

void pcbios_update_cursor_position()
{
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	MyGetConsoleScreenBufferInfo(hConOut, &csbi);
	if(!restore_console_size) {
		scr_top = csbi.srWindow.Top;
	}
	mem[0x450 + mem[0x462] * 2] = csbi.dwCursorPosition.X;
	mem[0x451 + mem[0x462] * 2] = csbi.dwCursorPosition.Y - scr_top;
}

int get_scan_lines()
{
	switch(mem[0x489] & 0x90) {
	case 0x00:
		return 350;
	case 0x10:
		return 400;
	case 0x80:
		return 200;
//	case 0x90:
//		return 480;
	}
	return 400;
}

#if 0
int get_default_char_height()
{
	switch(mem[0x489] & 0x90) {
	case 0x00:
		return 14;
	case 0x10:
		return 16;
	case 0x80:
		return 8;
	}
	return 16;
}
#endif

inline void pcbios_int_10h_00h()
{
	if(video_card_type == VIDEO_CARD_CGA) {
		if((CPU_AL & 0x7f) != 0x00 &&
		   (CPU_AL & 0x7f) != 0x01 &&
		   (CPU_AL & 0x7f) != 0x02 &&
		   (CPU_AL & 0x7f) != 0x03) {
			return;
		}
	} else if(video_card_type == VIDEO_CARD_MDA) {
		if((CPU_AL & 0x7f) != 0x07) {
			return;
		}
	} else {
		if((CPU_AL & 0x7f) == 0x07) {
			return;
		}
	}
	switch(CPU_AL & 0x7f) {
	case 0x70: // V-Text Mode
	case 0x71: // Extended CGA V-Text Mode
		pcbios_set_console_size(scr_width, scr_height, !(CPU_AL & 0x80));
		break;
	case 0x73: // Extended CGA Text Mode
	case 0x74: // J-3100 DCGA (mono)
	case 0x75: // J-3100 DCGA
	case 0x02: // CGA Text Mode (gray)
	case 0x03: // CGA Text Mode
	case 0x07: // MDA Text Mode (mono)
		change_console_size(80, 25); // for Windows10
		pcbios_set_font_size(font_width, font_height);
		pcbios_set_console_size(80, 25, !(CPU_AL & 0x80));
		break;
	case 0x64: // J-3100 DCGA (mono)
	case 0x65: // J-3100 DCGA
		change_console_size(80, 20); // for Windows10
		pcbios_set_font_size(font_width, font_height);
		pcbios_set_console_size(80, 20, !(CPU_AL & 0x80));
		break;
	case 0x00: // CGA Text Mode (gray)
	case 0x01: // CGA Text Mode
		change_console_size(40, 25);
		pcbios_set_font_size(font_width, font_height);
		pcbios_set_console_size(40, 25, !(CPU_AL & 0x80));
		break;
	default:
		return;
	}
	if(CPU_AL & 0x80) {
		mem[0x487] |= 0x80;
	} else {
		mem[0x487] &= ~0x80;
	}
	if((CPU_AL & 0x7f) == 0x07) {
		*(UINT16 *)(mem + 0x463) = 0x3b4;
	} else {
		*(UINT16 *)(mem + 0x463) = 0x3d4;
	}
	mem[0x449] = CPU_AL & 0x7f;
	switch_alt_buffer();
}

inline void pcbios_int_10h_01h()
{
	mem[0x460] = CPU_CL;
	mem[0x461] = CPU_CH;
	
	int size = (int)(CPU_CL & 7) - (int)(CPU_CH & 7) + 1;
	
	if(!((CPU_CH & 0x20) != 0 || size < 0)) {
		ci_new.bVisible = TRUE;
		ci_new.dwSize = (size + 2) * 100 / (8 + 2);
	} else {
		ci_new.bVisible = FALSE;
	}
}

inline void pcbios_int_10h_02h()
{
	// continuously setting the cursor effectively stops it blinking
	if(mem[0x462] == CPU_BH && (CPU_DL != mem[0x450 + CPU_BH * 2] || CPU_DH != mem[0x451 + CPU_BH * 2] || cursor_moved_by_crtc)) {
		COORD co;
		co.X = CPU_DL;
		co.Y = CPU_DH + scr_top;
		
		// some programs hide the cursor by moving it off screen
		static bool hidden = false;
		
		if(CPU_DH >= scr_height || !MySetConsoleCursorPosition(hConOut, co)) {
			if(ci_new.bVisible) {
				ci_new.bVisible = FALSE;
				hidden = true;
			}
		} else if(hidden) {
			if(!ci_new.bVisible) {
				ci_new.bVisible = TRUE;
			}
			hidden = false;
		}
		cursor_moved_by_crtc = false;
	}
	mem[0x450 + (CPU_BH % vram_pages) * 2] = CPU_DL;
	mem[0x451 + (CPU_BH % vram_pages) * 2] = CPU_DH;
}

inline void pcbios_int_10h_03h()
{
	CPU_DL = mem[0x450 + (CPU_BH % vram_pages) * 2];
	CPU_DH = mem[0x451 + (CPU_BH % vram_pages) * 2];
	CPU_CL = mem[0x460];
	CPU_CH = mem[0x461];
}

inline void pcbios_int_10h_05h()
{
	if(CPU_AL >= vram_pages) {
		return;
	}
	if(mem[0x462] != CPU_AL) {
		if(use_vram_thread) {
			vram_flush();
		}
		SMALL_RECT rect;
		SET_RECT(rect, 0, scr_top, scr_width - 1, scr_top + scr_height - 1);
		ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
		
		for(int y = 0, ofs = pcbios_get_shadow_buffer_address(mem[0x462]); y < scr_height; y++) {
			for(int x = 0; x < scr_width; x++) {
				mem[ofs++] = SCR_BUF(y,x).Char.AsciiChar;
				mem[ofs++] = SCR_BUF(y,x).Attributes;
			}
		}
		for(int y = 0, ofs = pcbios_get_shadow_buffer_address(CPU_AL); y < scr_height; y++) {
			for(int x = 0; x < scr_width; x++) {
				SCR_BUF(y,x).Char.AsciiChar = mem[ofs++];
				SCR_BUF(y,x).Attributes = mem[ofs++];
			}
		}
		MyWriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
		
		COORD co;
		co.X = mem[0x450 + CPU_AL * 2];
		co.Y = mem[0x451 + CPU_AL * 2] + scr_top;
		if(co.Y < scr_top + scr_height) {
			MySetConsoleCursorPosition(hConOut, co);
		}
		cursor_moved_by_crtc = false;
	}
	mem[0x462] = CPU_AL;
	*(UINT16 *)(mem + 0x44e) = CPU_AL * VIDEO_REGEN;
	int regen = min(scr_width * scr_height * 2, 0x8000);
	text_vram_top_address = pcbios_get_text_vram_address(mem[0x462]);
	text_vram_end_address = text_vram_top_address + regen;
	shadow_buffer_top_address = pcbios_get_shadow_buffer_address(mem[0x462]);
	shadow_buffer_end_address = shadow_buffer_top_address + regen;
	cursor_position_address = 0x450 + mem[0x462] * 2;
}

inline void pcbios_int_10h_06h()
{
	if(CPU_CH >= scr_height || CPU_CH > CPU_DH ||
	   CPU_CL >= scr_width  || CPU_CL > CPU_DL) {
		return;
	}
	if(use_vram_thread) {
		vram_flush();
	}
	SMALL_RECT rect;
	SET_RECT(rect, 0, scr_top, scr_width - 1, scr_top + scr_height - 1);
	ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
	
	int right = min(CPU_DL, scr_width - 1);
	int bottom = min(CPU_DH, scr_height - 1);
	
	if(CPU_AL == 0) {
		for(int y = CPU_CH; y <= bottom; y++) {
			for(int x = CPU_CL, ofs = pcbios_get_shadow_buffer_address(mem[0x462], CPU_CL, y); x <= right; x++) {
				mem[ofs++] = SCR_BUF(y,x).Char.AsciiChar = ' ';
				mem[ofs++] = SCR_BUF(y,x).Attributes = CPU_BH;
			}
		}
	} else {
		for(int y = CPU_CH, y2 = min(CPU_CH + CPU_AL, bottom + 1); y <= bottom; y++, y2++) {
			for(int x = CPU_CL, ofs = pcbios_get_shadow_buffer_address(mem[0x462], CPU_CL, y); x <= right; x++) {
				if(y2 <= bottom) {
					SCR_BUF(y,x) = SCR_BUF(y2,x);
				} else {
					SCR_BUF(y,x).Char.AsciiChar = ' ';
					SCR_BUF(y,x).Attributes = CPU_BH;
				}
				mem[ofs++] = SCR_BUF(y,x).Char.AsciiChar;
				mem[ofs++] = SCR_BUF(y,x).Attributes;
			}
		}
	}
	MyWriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
}

inline void pcbios_int_10h_07h()
{
	if(CPU_CH >= scr_height || CPU_CH > CPU_DH ||
	   CPU_CL >= scr_width  || CPU_CL > CPU_DL) {
		return;
	}
	if(use_vram_thread) {
		vram_flush();
	}
	SMALL_RECT rect;
	SET_RECT(rect, 0, scr_top, scr_width - 1, scr_top + scr_height - 1);
	ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
	
	int right = min(CPU_DL, scr_width - 1);
	int bottom = min(CPU_DH, scr_height - 1);
	
	if(CPU_AL == 0) {
		for(int y = CPU_CH; y <= bottom; y++) {
			for(int x = CPU_CL, ofs = pcbios_get_shadow_buffer_address(mem[0x462], CPU_CL, y); x <= right; x++) {
				mem[ofs++] = SCR_BUF(y,x).Char.AsciiChar = ' ';
				mem[ofs++] = SCR_BUF(y,x).Attributes = CPU_BH;
			}
		}
	} else {
		for(int y = bottom, y2 = max(CPU_CH - 1, bottom - CPU_AL); y >= CPU_CH; y--, y2--) {
			for(int x = CPU_CL, ofs = pcbios_get_shadow_buffer_address(mem[0x462], CPU_CL, y); x <= right; x++) {
				if(y2 >= CPU_CH) {
					SCR_BUF(y,x) = SCR_BUF(y2,x);
				} else {
					SCR_BUF(y,x).Char.AsciiChar = ' ';
					SCR_BUF(y,x).Attributes = CPU_BH;
				}
				mem[ofs++] = SCR_BUF(y,x).Char.AsciiChar;
				mem[ofs++] = SCR_BUF(y,x).Attributes;
			}
		}
	}
	MyWriteConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
}

inline void pcbios_int_10h_08h()
{
	short co_X;
	COORD co;
	DWORD num;
	
	co_X = mem[0x450 + (CPU_BH % vram_pages) * 2];
	co.X = 0;
	co.Y = mem[0x451 + (CPU_BH % vram_pages) * 2];
	
	if(mem[0x462] == CPU_BH) {
		co.Y += scr_top;
		if(use_vram_thread) {
			vram_flush();
		}
		ReadConsoleOutputCharacterA(hConOut, scr_char, scr_width, co, &num);
		ReadConsoleOutputAttribute(hConOut, scr_attr, scr_width, co, &num);
		CPU_AL = scr_char[co_X];
		CPU_AH = scr_attr[co_X];
	} else {
		CPU_AX = *(UINT16 *)(mem + pcbios_get_shadow_buffer_address(CPU_BH, co_X, co.Y));
	}
}

inline void pcbios_int_10h_09h()
{
	COORD co;
	
	co.X = mem[0x450 + (CPU_BH % vram_pages) * 2];
	co.Y = mem[0x451 + (CPU_BH % vram_pages) * 2];
	
	int dest = pcbios_get_shadow_buffer_address(CPU_BH, co.X, co.Y);
	int end = min(dest + CPU_CX * 2, pcbios_get_shadow_buffer_address(CPU_BH, 0, scr_height));
	
	if(mem[0x462] == CPU_BH) {
		enter_vram_lock();
		int vram = pcbios_get_shadow_buffer_address(CPU_BH);
		while(dest < end) {
			write_text_vram(dest - vram, CPU_AL, CPU_BL);
			mem[dest++] = CPU_AL;
			mem[dest++] = CPU_BL;
		}
		leave_vram_lock();
	} else {
		while(dest < end) {
			mem[dest++] = CPU_AL;
			mem[dest++] = CPU_BL;
		}
	}
}

inline void pcbios_int_10h_0ah()
{
	COORD co;
	
	co.X = mem[0x450 + (CPU_BH % vram_pages) * 2];
	co.Y = mem[0x451 + (CPU_BH % vram_pages) * 2];
	
	int dest = pcbios_get_shadow_buffer_address(CPU_BH, co.X, co.Y);
	int end = min(dest + CPU_CX * 2, pcbios_get_shadow_buffer_address(CPU_BH, 0, scr_height));
	
	if(mem[0x462] == CPU_BH) {
		enter_vram_lock();
		int vram = pcbios_get_shadow_buffer_address(CPU_BH);
		while(dest < end) {
			write_text_vram(dest - vram, CPU_AL, mem[dest + 1]);
			mem[dest++] = CPU_AL;
			dest++;
		}
		leave_vram_lock();
	} else {
		while(dest < end) {
			mem[dest++] = CPU_AL;
			dest++;
		}
	}
}

inline void pcbios_int_10h_0ch()
{
	if(use_vt) { // this can't work in vt mode
		CPU_SET_C_FLAG(1);
		return;
	}
	HDC hdc = get_console_window_device_context();
	
	if(hdc != NULL) {
		BYTE r = (CPU_AL & 2) ? 255 : 0;
		BYTE g = (CPU_AL & 4) ? 255 : 0;
		BYTE b = (CPU_AL & 1) ? 255 : 0;
		
		if(CPU_AL & 0x80) {
			COLORREF color = GetPixel(hdc, CPU_CX, CPU_DX);
			if(color != CLR_INVALID) {
				r ^= ((DWORD)color & 0x0000ff) ? 255 : 0;
				g ^= ((DWORD)color & 0x00ff00) ? 255 : 0;
				b ^= ((DWORD)color & 0xff0000) ? 255 : 0;
			}
		}
		SetPixel(hdc, CPU_CX, CPU_DX, RGB(r, g, b));
	}
}

inline void pcbios_int_10h_0dh()
{
	if(use_vt) { // this can't work in vt mode
		CPU_SET_C_FLAG(1);
		return;
	}
	HDC hdc = get_console_window_device_context();
	BYTE r = 0;
	BYTE g = 0;
	BYTE b = 0;
	
	if(hdc != NULL) {
		COLORREF color = GetPixel(hdc, CPU_CX, CPU_DX);
		if(color != CLR_INVALID) {
			r = ((DWORD)color & 0x0000ff) ? 255 : 0;
			g = ((DWORD)color & 0x00ff00) ? 255 : 0;
			b = ((DWORD)color & 0xff0000) ? 255 : 0;
		}
	}
	CPU_AL = ((b != 0) ? 1 : 0) | ((r != 0) ? 2 : 0) | ((g != 0) ? 4 : 0);
}

inline void pcbios_int_10h_0eh()
{
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	DWORD num;
	COORD co;
	
	if(cursor_moved_by_crtc) {
		if(!restore_console_size && !use_vt) {
			GetConsoleScreenBufferInfo(hConOut, &csbi);
			scr_top = csbi.srWindow.Top;
		}
		co.X = mem[0x450 + CPU_BH * 2];
		co.Y = mem[0x451 + CPU_BH * 2] + scr_top;
		MySetConsoleCursorPosition(hConOut, co);
		cursor_moved_by_crtc = false;
	}
	co.X = mem[0x450 + mem[0x462] * 2];
	co.Y = mem[0x451 + mem[0x462] * 2];
	
	if(CPU_AL == 7) {
		//MessageBeep(-1);
	} else if(CPU_AL == 8 || CPU_AL == 10 || CPU_AL == 13) {
		if(CPU_AL == 10 && use_vram_thread) {
			vram_flush();
		}
		WriteConsoleA(hConOut, &CPU_AL, 1, &num, NULL);
		cursor_moved = true;
	} else {
		int dest = pcbios_get_shadow_buffer_address(mem[0x462], co.X, co.Y);
		enter_vram_lock();
		int vram = pcbios_get_shadow_buffer_address(mem[0x462]);
		write_text_vram(dest - vram, CPU_AL, mem[dest + 1]);
		leave_vram_lock();
		if(++co.X == scr_width) {
			co.X = 0;
			if(++co.Y == scr_height) {
				if(use_vram_thread) {
					vram_flush();
				}
				WriteConsoleA(hConOut, "\n", 1, &num, NULL);
				cursor_moved = true;
			}
		}
		if(!cursor_moved) {
			co.Y += scr_top;
			MySetConsoleCursorPosition(hConOut, co);
			cursor_moved = true;
		}
		mem[dest] = CPU_AL;
	}
}

inline void pcbios_int_10h_0fh()
{
	CPU_AL = mem[0x449];
	CPU_AH = mem[0x44a];
	CPU_BH = mem[0x462];
}

inline void pcbios_int_10h_10h()
{
	switch(CPU_AL) {
	case 0x00:
		vga_attrib_regs[CPU_BL & 31] = CPU_BH;
		break;
	case 0x01:
		vga_attrib_regs[0x11] = CPU_BH;
		break;
	case 0x02:
		for(int i = 0; i < 17; i++) {
			vga_attrib_regs[(i < 16) ? i : 0x11] = mem[CPU_ES_BASE + CPU_DX + i];
		}
		break;
	case 0x03:
		mem[0x465] &= ~0x20 | (CPU_BL << 5);
		break;
	case 0x07:
		CPU_BH = vga_attrib_regs[CPU_BL & 31];
		break;
	case 0x08:
		CPU_BH = vga_attrib_regs[0x11];
		break;
	case 0x09:
		for(int i = 0; i < 17; i++) {
			mem[CPU_ES_BASE + CPU_DX + i] = vga_attrib_regs[(i < 16) ? i : 0x11];
		}
		break;
	case 0x10:
		if(CPU_BX < 256) {
			vga_dac_regs[CPU_BX * 3 + 0] = CPU_DH;
			vga_dac_regs[CPU_BX * 3 + 1] = CPU_CH;
			vga_dac_regs[CPU_BX * 3 + 2] = CPU_CL;
		}
		break;
	case 0x12:
		for(int i = 0; i < CPU_CX; i++) {
			if(CPU_BX + i < 256) {
				vga_dac_regs[(CPU_BX + i) * 3 + 0] = mem[CPU_ES_BASE + CPU_DX + i * 3 + 0];
				vga_dac_regs[(CPU_BX + i) * 3 + 0] = mem[CPU_ES_BASE + CPU_DX + i * 3 + 1];
				vga_dac_regs[(CPU_BX + i) * 3 + 0] = mem[CPU_ES_BASE + CPU_DX + i * 3 + 2];
			}
		}
		break;
	case 0x15:
		if(CPU_BX < 256) {
			CPU_DH = vga_dac_regs[CPU_BX * 3 + 0];
			CPU_CH = vga_dac_regs[CPU_BX * 3 + 1];
			CPU_CL = vga_dac_regs[CPU_BX * 3 + 2];
		}
		break;
	case 0x17:
		for(int i = 0; i < CPU_CX; i++) {
			if(CPU_BX + i < 256) {
				mem[CPU_ES_BASE + CPU_DX + i * 3 + 0] = vga_dac_regs[(CPU_BX + i) * 3 + 0];
				mem[CPU_ES_BASE + CPU_DX + i * 3 + 0] = vga_dac_regs[(CPU_BX + i) * 3 + 0];
				mem[CPU_ES_BASE + CPU_DX + i * 3 + 0] = vga_dac_regs[(CPU_BX + i) * 3 + 0];
			}
		}
		break;
	case 0x18:
		vga_pixel_mask = CPU_BL;
		break;
	case 0x19:
		CPU_BL = vga_pixel_mask;
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_11h()
{
	switch(CPU_AL) {
	case 0x00:
	case 0x10:
		if(CPU_BH) {
			change_console_size(80, 25); // for Windows10
			if(!pcbios_set_font_size(font_width, (int)CPU_BH)) {
				for(int h = min(font_height, (int)CPU_BH); h <= max(font_height, (int)CPU_BH); h++) {
					if(h != (int)CPU_BH) {
						if(pcbios_set_font_size(font_width, h)) {
							break;
						}
					}
				}
			}
			pcbios_set_console_size(80, get_scan_lines() / CPU_BH, true);
		}
		break;
	case 0x01:
	case 0x11:
		change_console_size(80, 28); // for Windows10
		if(!pcbios_set_font_size(font_width, 14)) {
			for(int h = min(font_height, 14); h <= max(font_height, 14); h++) {
				if(h != 14) {
					if(pcbios_set_font_size(font_width, h)) {
						break;
					}
				}
			}
		}
		pcbios_set_console_size(80, get_scan_lines() / 14, true);
		break;
	case 0x02:
	case 0x12:
		change_console_size(80, 25); // for Windows10
		if(!pcbios_set_font_size(8, 8)) {
			bool success = false;
			for(int y = 8; y <= 14; y++) {
				for(int x = min(font_width, 6); x <= max(font_width, 8); x++) {
					if(pcbios_set_font_size(x, y)) {
						success = true;
						break;
					}
				}
			}
			if(!success) {
				pcbios_set_font_size(font_width, font_height);
			}
		}
		pcbios_set_console_size(80, get_scan_lines() / 8, true);
		break;
	case 0x04:
	case 0x14:
		change_console_size(80, 25); // for Windows10
		pcbios_set_font_size(font_width, font_height);
		pcbios_set_console_size(80, get_scan_lines() / 16, true);
		break;
	case 0x18:
		change_console_size(80, 25); // for Windows10
		pcbios_set_font_size(font_width, font_height);
		pcbios_set_console_size(80, 25, true);
		break;
	case 0x30:
		CPU_LOAD_SREG(CPU_ES_INDEX, 0x0000);
		CPU_BP = 0;
		CPU_CX = mem[0x485];
		CPU_DL = mem[0x484];
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_12h()
{
	UINT8 modebits;
	
	switch(CPU_BL) {
	case 0x10:
		if(video_card_type >= VIDEO_CARD_EGA) {
			if((CPU_AL & 0x7f) == 0x07) {
				CPU_BH = 0x01;
			} else {
				CPU_BH = 0x00;
			}
			CPU_BL = 0x03;
			CPU_CH = mem[0x488] >> 4;
			CPU_CL = mem[0x488] & 0x0f;
		}
		break;
	case 0x30:
		modebits = mem[0x489] & 0x90;
		switch(CPU_AL) {
		case 0:
			modebits = 0x80;
			break;
		case 1:
			modebits = 0x00;
			break;
		case 2:
			modebits = 0x10;
			break;
//		case 3:
//			modebits = 0x90;
//			break;
		}
		mem[0x489] = (mem[0x489] & ~0x90) | modebits;
		CPU_AL = 0x12; // success
		break;
	}
}

inline void pcbios_int_10h_13h()
{
	int ofs = CPU_ES_BASE + CPU_BP;
	COORD co;
	DWORD num;
	
	co.X = CPU_DL;
	co.Y = CPU_DH + scr_top;
	
	if(use_vram_thread) {
		vram_flush();
	}
	switch(CPU_AL) {
	case 0x00:
	case 0x01:
		if(mem[0x462] == CPU_BH) {
			CONSOLE_SCREEN_BUFFER_INFO csbi;
			MyGetConsoleScreenBufferInfo(hConOut, &csbi);
			MySetConsoleCursorPosition(hConOut, co);
			
			if(csbi.wAttributes != CPU_BL) {
				MySetConsoleTextAttribute(hConOut, CPU_BL);
			}
			WriteConsoleA(hConOut, &mem[ofs], CPU_CX, &num, NULL);
			
			if(csbi.wAttributes != CPU_BL) {
				MySetConsoleTextAttribute(hConOut, csbi.wAttributes);
			}
			if(CPU_AL == 0x00) {
				if(!restore_console_size && !use_vt) {
					GetConsoleScreenBufferInfo(hConOut, &csbi);
					scr_top = csbi.srWindow.Top;
				}
				co.X = mem[0x450 + CPU_BH * 2];
				co.Y = mem[0x451 + CPU_BH * 2] + scr_top;
				MySetConsoleCursorPosition(hConOut, co);
			} else {
				cursor_moved = true;
			}
			cursor_moved_by_crtc = false;
		} else {
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x02:
	case 0x03:
		if(mem[0x462] == CPU_BH) {
			CONSOLE_SCREEN_BUFFER_INFO csbi;
			MyGetConsoleScreenBufferInfo(hConOut, &csbi);
			MySetConsoleCursorPosition(hConOut, co);
			
			WORD wAttributes = -1;
			for(int i = 0; i < CPU_CX; i++, ofs += 2) {
				if(wAttributes != mem[ofs + 1]) {
					MySetConsoleTextAttribute(hConOut, mem[ofs + 1]);
					wAttributes = mem[ofs + 1];
				}
				WriteConsoleA(hConOut, &mem[ofs], 1, &num, NULL);
			}
			if(csbi.wAttributes != wAttributes) {
				MySetConsoleTextAttribute(hConOut, csbi.wAttributes);
			}
			if(CPU_AL == 0x02) {
				co.X = mem[0x450 + CPU_BH * 2];
				co.Y = mem[0x451 + CPU_BH * 2] + scr_top;
				MySetConsoleCursorPosition(hConOut, co);
			} else {
				cursor_moved = true;
			}
			cursor_moved_by_crtc = false;
		} else {
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x10:
	case 0x11:
		if(mem[0x462] == CPU_BH) {
			ReadConsoleOutputCharacterA(hConOut, scr_char, CPU_CX, co, &num);
			ReadConsoleOutputAttribute(hConOut, scr_attr, CPU_CX, co, &num);
			for(int i = 0; i < num; i++) {
				mem[ofs++] = scr_char[i];
				mem[ofs++] = scr_attr[i];
				if(CPU_AL & 0x01) {
					mem[ofs++] = 0;
					mem[ofs++] = 0;
				}
			}
		} else {
			for(int i = 0, src = pcbios_get_shadow_buffer_address(CPU_BH, co.X, co.Y - scr_top); i < CPU_CX; i++) {
				mem[ofs++] = mem[src++];
				mem[ofs++] = mem[src++];
				if(CPU_AL & 0x01) {
					mem[ofs++] = 0;
					mem[ofs++] = 0;
				}
				if(++co.X == scr_width) {
					if(++co.Y == scr_height) {
						break;
					}
					co.X = 0;
				}
			}
		}
		break;
	case 0x12: // ???
	case 0x13: // ???
	case 0x20:
	case 0x21:
		if(mem[0x462] == CPU_BH) {
			int len = min(CPU_CX, scr_width * scr_height);
			for(int i = 0; i < len; i++) {
				scr_char[i] = mem[ofs++];
				scr_attr[i] = mem[ofs++];
				if(CPU_AL & 0x01) {
					ofs += 2;
				}
			}
			MyWriteConsoleOutputCharAttrA(hConOut, scr_char, scr_attr, len, co);
		} else {
			for(int i = 0, dest = pcbios_get_shadow_buffer_address(CPU_BH, co.X, co.Y - scr_top); i < CPU_CX; i++) {
				mem[dest++] = mem[ofs++];
				mem[dest++] = mem[ofs++];
				if(CPU_AL & 0x01) {
					ofs += 2;
				}
				if(++co.X == scr_width) {
					if(++co.Y == scr_height) {
						break;
					}
					co.X = 0;
				}
			}
		}
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_18h()
{
	switch(CPU_AL) {
	case 0x00:
	case 0x01:
//		CPU_AL = 0x86;
		CPU_AL = 0x00;
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_1ah()
{
	switch(CPU_AL) {
	case 0x00:
		if(video_card_type == VIDEO_CARD_VGA) {
			CPU_AL = 0x1a;
			CPU_BL = 0x08; // VGA
			CPU_BH = 0x00;
		}
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_1bh()
{
	if(CPU_BX) {
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		return;
	}
	int offs = CPU_ES_BASE + CPU_DI;
	memset(mem + offs, 0, 64);
	memcpy(mem + offs + 4, mem + 0x449, 0x19);
	mem[offs + 0x22] = mem[0x484];
	CPU_AL = 0x1b;
}

inline void pcbios_int_10h_1dh()
{
	switch(CPU_AL) {
	case 0x00:
		// DOS/V Shift Status Line Control is not supported
		CPU_SET_C_FLAG(1);
		break;
	case 0x01:
		break;
	case 0x02:
		CPU_BX = 0;
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_4fh()
{
	switch(CPU_AL) {
	case 0x00:
		CPU_AH = 0x02; // not supported
		break;
	case 0x01:
	case 0x02:
	case 0x03:
	case 0x04:
	case 0x05:
	case 0x06:
	case 0x07:
	case 0x08:
	case 0x09:
	case 0x0a:
	case 0x0b:
	case 0x0c:
		CPU_AH = 0x01; // failed
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_50h()
{
	static int mode = -1;
	
	if(mode == -1) {
		if(get_output_code_page() == 932) {
			mode = 81;
		} else {
			mode = 1;
		}
	}
	switch(CPU_AL) {
	case 0x00:
		if(CPU_BX == 1 || CPU_BX == 81) {
			mode = CPU_BX;
			CPU_AL = 0x00;
		} else {
			CPU_AL = 0x01;
		}
		break;
	case 0x01:
		CPU_BX = mode;
		CPU_AL = 0x00;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x16, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

#if 0
inline void pcbios_int_10h_52h()
{
	static UINT16 addr = 0;
	int regen1 = scr_width * scr_height * 2;
	int regen2 = min(regen1, 0x8000);
	
	switch(CPU_AL) {
	case 0x00:
		if(CPU_BX) {
			shadow_buffer_top_address = CPU_BX << 4;
			shadow_buffer_end_address = shadow_buffer_top_address + regen1;
		} else {
			shadow_buffer_top_address = pcbios_get_shadow_buffer_address(mem[0x462]);
			shadow_buffer_end_address = shadow_buffer_top_address + regen2;
		}
		addr = CPU_BX;
		break;
	case 0x01:
		CPU_BX = addr;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x16, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}
#endif

inline void pcbios_int_10h_82h()
{
	static UINT8 scroll_mode = 0;
	static UINT8 cursor_mode = 0;
	
	switch(CPU_AL) {
	case 0x00:
		if(CPU_BL != 0xff) {
			CPU_AL = scroll_mode;
			scroll_mode = CPU_BL;
		} else {
			CPU_AL = scroll_mode;
		}
		break;
	case 0x04:
		if(CPU_BL != 0xff) {
			CPU_AL = cursor_mode;
			cursor_mode = CPU_BL;
		} else {
			CPU_AL = cursor_mode;
		}
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_10h_83h()
{
	static UINT8 mode = 0;
	
	switch(CPU_AL) {
	case 0x00:
		CPU_AX = 0; // offset???
		CPU_LOAD_SREG(CPU_ES_INDEX, SHADOW_BUF_TOP >> 4);
		CPU_BX = (SHADOW_BUF_TOP & 0x0f);
		break;
	default:
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

#define IS_SJIS(hi, lo) ((0x81 <= (hi) && (hi) <= 0x9f) || (0xe0 <= (hi) && (hi) <= 0xef)) && ((0x40 <= (lo) && (lo) <= 0x7e) || (0x80 <= (lo) && (lo) <= 0xfc))

inline void pcbios_int_10h_85h()
{
	short co_X;
	COORD co;
	DWORD num;
	
	co_X = mem[0x450];
	co.X = 0;
	co.Y = mem[0x451];
	
	co.Y += scr_top;
	if(use_vram_thread) {
		vram_flush();
	}
	ReadConsoleOutputCharacterA(hConOut, scr_char, scr_width, co, &num);
	
	if(co_X > 0 && IS_SJIS(scr_char[co_X - 1], scr_char[co_X])) {
		CPU_AL = 0x02;
	} else if(IS_SJIS(scr_char[co_X], scr_char[co_X + 1])) {
		CPU_AL = 0x01;
	} else {
		CPU_AL = 0x00;
	}
}

inline void pcbios_int_10h_90h()
{
	CPU_AL = mem[0x449];
}

inline void pcbios_int_10h_91h()
{
	if(video_card_type == VIDEO_CARD_MDA) {
		CPU_AL = 0x00;
	} else if(video_card_type == VIDEO_CARD_CGA) {
		CPU_AL = 0x02;
	} else if(video_card_type == VIDEO_CARD_EGA) {
		CPU_AL = 0x03;
	} else if(video_card_type == VIDEO_CARD_VGA) {
		CPU_AL = 0x04;
	}
}

inline void pcbios_int_10h_efh()
{
	CPU_DX = 0xffff;
}

inline void pcbios_int_10h_f0h()
{
	switch(CPU_DX) {
	case 0x00:
		CPU_BL = crtc_regs[CPU_BL & 31];
		break;
	case 0x08:
		CPU_BL = vga_seq_regs[CPU_BL & 7];
		break;
	case 0x10:
		CPU_BL = vga_gfx_regs[CPU_BL & 15];
		break;
	case 0x18:
		CPU_BL = vga_attrib_regs[CPU_BL & 31];
		break;
	case 0x20:
		CPU_BL = read_io_byte(0x3c2);
		break;
	case 0x28:
		if(mem[0x449] == 0x07) {
			CPU_BL = read_io_byte(0x3ba);
		} else {
			CPU_BL = read_io_byte(0x3da);
		}
		break;
	case 0x30:
		CPU_BL = read_io_byte(0x3cc);
		break;
	case 0x38:
		CPU_BL = read_io_byte(0x3ca);
		break;
	}
}

inline void pcbios_int_10h_f1h()
{
	switch(CPU_DX) {
	case 0x00:
		crtc_regs[CPU_BL & 31] = CPU_BH;
		break;
	case 0x08:
		vga_seq_regs[CPU_BL & 7] = CPU_BH;
		break;
	case 0x10:
		vga_gfx_regs[CPU_BL & 15] = CPU_BH;
		break;
	case 0x18:
		vga_attrib_regs[CPU_BL & 31] = CPU_BH;
		break;
	case 0x20:
		write_io_byte(0x3c2, CPU_BL);
		break;
	case 0x28:
		if(mem[0x449] == 0x07) {
			write_io_byte(0x3ba, CPU_BL);
		} else {
			write_io_byte(0x3da, CPU_BL);
		}
		break;
	case 0x30:
		write_io_byte(0x3cc, CPU_BL);
		break;
	case 0x38:
		write_io_byte(0x3ca, CPU_BL);
		break;
	}
}

inline void pcbios_int_10h_f2h()
{
	UINT32 offset = CPU_ES_BASE + CPU_BX;
	
	switch(CPU_DX) {
	case 0x00:
		for(int i = 0; i < CPU_CL; i++) {
			mem[offset + i] = crtc_regs[(CPU_CH + i) & 31];
		}
		break;
	case 0x08:
		for(int i = 0; i < CPU_CL; i++) {
			mem[offset + i] = vga_seq_regs[(CPU_CH + i) & 7];
		}
		break;
	case 0x10:
		for(int i = 0; i < CPU_CL; i++) {
			mem[offset + i] = vga_gfx_regs[(CPU_CH + i) & 15];
		}
		break;
	case 0x18:
		for(int i = 0; i < CPU_CL; i++) {
			mem[offset + i] = vga_attrib_regs[(CPU_CH + i) & 31];
		}
	}
}

inline void pcbios_int_10h_f3h()
{
	UINT32 offset = CPU_ES_BASE + CPU_BX;
	
	switch(CPU_DX) {
	case 0x00:
		for(int i = 0; i < CPU_CL; i++) {
			crtc_regs[(CPU_CH + i) & 31] = mem[offset + i];
		}
		break;
	case 0x08:
		for(int i = 0; i < CPU_CL; i++) {
			vga_seq_regs[(CPU_CH + i) & 7] = mem[offset + i];
		}
		break;
	case 0x10:
		for(int i = 0; i < CPU_CL; i++) {
			vga_gfx_regs[(CPU_CH + i) & 15] = mem[offset + i];
		}
		break;
	case 0x18:
		for(int i = 0; i < CPU_CL; i++) {
			vga_attrib_regs[(CPU_CH + i) & 31] = mem[offset + i];
		}
	}
}

inline void pcbios_int_10h_f4h()
{
	UINT32 offset = CPU_ES_BASE + CPU_BX;
	
	for(int i = 0; i < CPU_CX; i++) {
		switch(*(UINT16 *)(mem + offset)) {
		case 0x00:
			mem[offset + 3] = crtc_regs[mem[offset + 2] & 31];
			break;
		case 0x08:
			mem[offset + 3] = vga_seq_regs[mem[offset + 2] & 7];
			break;
		case 0x10:
			mem[offset + 3] = vga_gfx_regs[mem[offset + 2] & 15];
			break;
		case 0x18:
			mem[offset + 3] = vga_attrib_regs[mem[offset + 2] & 31];
			break;
		case 0x20:
			mem[offset + 3] = read_io_byte(0x3c2);
			break;
		case 0x28:
			if(mem[0x449] == 0x07) {
				mem[offset + 3] = read_io_byte(0x3ba);
			} else {
				mem[offset + 3] = read_io_byte(0x3da);
			}
			break;
		case 0x30:
			mem[offset + 3] = read_io_byte(0x3cc);
			break;
		case 0x38:
			mem[offset + 3] = read_io_byte(0x3ca);
			break;
		}
		offset += 4;
	}
}

inline void pcbios_int_10h_f5h()
{
	UINT32 offset = CPU_ES_BASE + CPU_BX;
	
	for(int i = 0; i < CPU_CX; i++) {
		UINT16 group = *(UINT16 *)(mem + offset);
		UINT8 num = mem[offset + 2];
		
		switch(*(UINT16 *)(mem + offset)) {
		case 0x00:
			crtc_regs[mem[offset + 2] & 31] = mem[offset + 3];
			break;
		case 0x08:
			vga_seq_regs[mem[offset + 2] & 7] = mem[offset + 3];
			break;
		case 0x10:
			vga_gfx_regs[mem[offset + 2] & 15] = mem[offset + 3];
			break;
		case 0x18:
			vga_attrib_regs[mem[offset + 2] & 31] = mem[offset + 3];
			break;
		case 0x20:
			write_io_byte(0x3c2, mem[offset + 3]);
			break;
		case 0x28:
			if(mem[0x449] == 0x07) {
				write_io_byte(0x3ba, mem[offset + 3]);
			} else {
				write_io_byte(0x3da, mem[offset + 3]);
			}
			break;
		case 0x30:
			write_io_byte(0x3cc, mem[offset + 3]);
			break;
		case 0x38:
			write_io_byte(0x3ca, mem[offset + 3]);
			break;
		}
		offset += 4;
	}
}

inline void pcbios_int_10h_fah()
{
	if(CPU_BX == 0x0000) {
		// just return something, used for mouse driver detection
		CPU_LOAD_SREG(CPU_ES_INDEX, 0xffff);
		CPU_BX = 0x0005;
	} else {
		unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x10, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
	}
}

inline void pcbios_int_10h_feh()
{
	if(mem[0x449] == 0x03 || mem[0x449] == 0x70 || mem[0x449] == 0x71 || mem[0x449] == 0x73) {
		CPU_LOAD_SREG(CPU_ES_INDEX, SHADOW_BUF_TOP >> 4);
		CPU_DI = (SHADOW_BUF_TOP & 0x0f);
	}
	int_10h_feh_called = true;
}

inline void pcbios_int_10h_ffh()
{
	if(mem[0x449] == 0x03 || mem[0x449] == 0x70 || mem[0x449] == 0x71 || mem[0x449] == 0x73) {
		COORD co;
		int size = CPU_CX;
		
		if(use_vram_thread) {
			vram_flush();
		}
		// workaround bug in wordperfect that only updates 2000 chars
		if((CPU_DI == 0) && (size == 2000)) {
			size = scr_width * scr_height;
		}
		co.X = (CPU_DI >> 1) % scr_width;
		co.Y = (CPU_DI >> 1) / scr_width;
		int ofs = pcbios_get_shadow_buffer_address(0, co.X, co.Y);
		int end = min(ofs + size * 2, pcbios_get_shadow_buffer_address(0, 0, scr_height));
		int len;
		for(len = 0; ofs < end; len++) {
			scr_char[len] = mem[ofs++];
			scr_attr[len] = mem[ofs++];
		}
		co.Y += scr_top;
		MyWriteConsoleOutputCharAttrA(hConOut, scr_char, scr_attr, len, co);
	}
	int_10h_ffh_called = true;
}

int pcbios_update_drive_param(int drive_num, int force_update)
{
	if(drive_num >= 0 && drive_num < 26) {
		drive_param_t *drive_param = &drive_params[drive_num];
		
		if(force_update || !drive_param->initialized) {
			drive_param->valid = 0;
			char dev[64];
			my_snprintf(dev, sizeof(dev), "\\\\.\\%c:", 'A' + drive_num);
			
			HANDLE hFile = CreateFileA(dev, 0, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
			if(hFile != INVALID_HANDLE_VALUE) {
				DWORD dwSize;
				if(DeviceIoControl(hFile, IOCTL_DISK_GET_DRIVE_GEOMETRY, NULL, 0, &drive_param->geometry, sizeof(DISK_GEOMETRY), &dwSize, NULL)) {
					drive_param->valid = 1;
				}
				CloseHandle(hFile);
			}
			drive_param->initialized = 1;
		}
		return(drive_param->valid);
	}
	return(0);
}

inline void pcbios_int_13h_00h()
{
	int drive_num = (CPU_DL & 0x80) ? ((CPU_DL & 0x7f) + 2) : (CPU_DL < 2) ? CPU_DL : -1;
	
	if(!(drive_num >= 0 && drive_num < 26)) {
		CPU_AH = 0x01; // no such drive
		CPU_SET_C_FLAG(1);
	} else if(!pcbios_update_drive_param(drive_num, 1)) {
		if(CPU_DL & 0x80) {
			CPU_AH = 0x05; // reset failed (hard disk)
		} else {
			CPU_AH = 0x80; // timeout (not ready)
		}
		CPU_SET_C_FLAG(1);
	} else {
		CPU_AH = 0x00; // successful completion
	}
}

inline void pcbios_int_13h_02h()
{
	int drive_num = (CPU_DL & 0x80) ? ((CPU_DL & 0x7f) + 2) : (CPU_DL < 2) ? CPU_DL : -1;
	
	if(CPU_AL == 0) {
		CPU_AH = 0x01; // invalid function in AH
		CPU_SET_C_FLAG(1);
	} else if(!(drive_num >= 0 && drive_num < 26)) {
		CPU_AH = 0x01; // no such drive
		CPU_SET_C_FLAG(1);
	} else if(!pcbios_update_drive_param(drive_num, 0)) {
		CPU_AH = 0xff; // sense operation failed (hard disk)
		CPU_AL = 0x00;
		CPU_SET_C_FLAG(1);
	} else {
		drive_param_t *drive_param = &drive_params[drive_num];
		DISK_GEOMETRY *geo = &drive_param->geometry;
		char dev[64];
		my_snprintf(dev, sizeof(dev), "\\\\.\\%c:", 'A' + drive_num);
		
		HANDLE hFile = CreateFileA(dev, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, NULL);
		if(hFile == INVALID_HANDLE_VALUE) {
			CPU_AH = 0xff; // sense operation failed (hard disk)
			CPU_AL = 0x00;
			CPU_SET_C_FLAG(1);
		} else {
			UINT32 sector_num = CPU_AL;
			UINT32 cylinder = CPU_CH | ((CPU_CL & 0xc0) << 2);
			UINT32 head = CPU_DH;
			UINT32 sector = CPU_CL & 0x3f;
			UINT32 top_sector = ((cylinder * drive_param->head_num() + head) * geo->SectorsPerTrack) + sector - 1;
			UINT32 buffer_addr = CPU_ES_BASE + CPU_BX;
			DWORD dwSize;
			// buffer address must be page-aligned to a 4KB boundary
			UINT8 *tmp_buffer = (UINT8 *)VirtualAlloc(NULL, sector_num * geo->BytesPerSector, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
			
			if(tmp_buffer != NULL) {
//				if(DeviceIoControl(hFile, FSCTL_LOCK_VOLUME, NULL, 0, NULL, 0, &dwSize, NULL) == 0) {
//					CPU_AH = 0xff; // sense operation failed (hard disk)
//					CPU_AL = 0x00;
//					CPU_SET_C_FLAG(1);
//				} else 
				if(SetFilePointer(hFile, top_sector * geo->BytesPerSector, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
					CPU_AH = 0x04; // sector not found/read error
					CPU_AL = 0x00;
					CPU_SET_C_FLAG(1);
				} else if(ReadFile(hFile, tmp_buffer, sector_num * geo->BytesPerSector, &dwSize, NULL) == 0) {
					CPU_AH = 0x04; // sector not found/read error
					CPU_AL = 0x00;
					CPU_SET_C_FLAG(1);
				} else {
					memcpy(mem + buffer_addr, tmp_buffer, sector_num * geo->BytesPerSector);
					CPU_AH = 0x00; // successful completion
				}
				VirtualFree(tmp_buffer, 0, MEM_RELEASE);
			} else {
				CPU_AH = 0x20; // controller failure
				CPU_AL = 0x00;
				CPU_SET_C_FLAG(1);
			}
			CloseHandle(hFile);
		}
	}
}

inline void pcbios_int_13h_03h()
{
	// this operation may cause serious damage for drives, so support only floppy disk...
	int drive_num = (CPU_DL & 0x80) ? ((CPU_DL & 0x7f) + 2) : (CPU_DL < 2) ? CPU_DL : -1;
	
	if(CPU_AL == 0) {
		CPU_AH = 0x01; // invalid function in AH
		CPU_SET_C_FLAG(1);
	} else if(!(drive_num >= 0 && drive_num < 26)) {
		CPU_AH = 0x01; // no such drive
		CPU_SET_C_FLAG(1);
	} else if(!pcbios_update_drive_param(drive_num, 0)) {
		CPU_AH = 0xff; // sense operation failed (hard disk)
		CPU_AL = 0x00;
		CPU_SET_C_FLAG(1);
	} else if(!drive_params[drive_num].is_fdd()) {
		CPU_AH = 0xff; // sense operation failed (hard disk)
		CPU_AL = 0x00;
		CPU_SET_C_FLAG(1);
	} else {
		drive_param_t *drive_param = &drive_params[drive_num];
		DISK_GEOMETRY *geo = &drive_param->geometry;
		char dev[64];
		my_snprintf(dev, sizeof(dev), "\\\\.\\%c:", 'A' + drive_num);
		
		HANDLE hFile = CreateFileA(dev, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, NULL);
		if(hFile == INVALID_HANDLE_VALUE) {
			CPU_AH = 0xff; // sense operation failed (hard disk)
			CPU_AL = 0x00;
			CPU_SET_C_FLAG(1);
		} else {
			UINT32 sector_num = CPU_AL;
			UINT32 cylinder = CPU_CH | ((CPU_CL & 0xc0) << 2);
			UINT32 head = CPU_DH;
			UINT32 sector = CPU_CL & 0x3f;
			UINT32 top_sector = ((cylinder * drive_param->head_num() + head) * geo->SectorsPerTrack) + sector - 1;
			UINT32 buffer_addr = CPU_ES_BASE + CPU_BX;
			DWORD dwSize;
			// buffer address must be page-aligned to a 4KB boundary
			UINT8 *tmp_buffer = (UINT8 *)VirtualAlloc(NULL, sector_num * geo->BytesPerSector, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
			
			if(tmp_buffer != NULL) {
				memcpy(tmp_buffer, mem + buffer_addr, sector_num * geo->BytesPerSector);
//				if(DeviceIoControl(hFile, FSCTL_LOCK_VOLUME, NULL, 0, NULL, 0, &dwSize, NULL) == 0) {
//					CPU_AH = 0xff; // sense operation failed (hard disk)
//					CPU_AL = 0x00;
//					CPU_SET_C_FLAG(1);
//				} else 
				if(SetFilePointer(hFile, top_sector * geo->BytesPerSector, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
					CPU_AH = 0x04; // sector not found/read error
					CPU_AL = 0x00;
					CPU_SET_C_FLAG(1);
				} else if(WriteFile(hFile, tmp_buffer, sector_num * geo->BytesPerSector, &dwSize, NULL) == 0) {
					CPU_AH = 0x04; // sector not found/read error
					CPU_AL = 0x00;
					CPU_SET_C_FLAG(1);
				} else {
					CPU_AH = 0x00; // successful completion
				}
				VirtualFree(tmp_buffer, 0, MEM_RELEASE);
			} else {
				CPU_AH = 0x20; // controller failure
				CPU_AL = 0x00;
				CPU_SET_C_FLAG(1);
			}
			CloseHandle(hFile);
		}
	}
}

inline void pcbios_int_13h_04h()
{
	int drive_num = (CPU_DL & 0x80) ? ((CPU_DL & 0x7f) + 2) : (CPU_DL < 2) ? CPU_DL : -1;
	
	if(CPU_AL == 0) {
		CPU_AH = 0x01; // invalid function in AH
		CPU_SET_C_FLAG(1);
	} else if(!(drive_num >= 0 && drive_num < 26)) {
		CPU_AH = 0x01; // no such drive
		CPU_SET_C_FLAG(1);
	} else if(!pcbios_update_drive_param(drive_num, 0)) {
		CPU_AH = 0x01; // drive inactive
		CPU_AL = 0x00;
		CPU_SET_C_FLAG(1);
	} else {
		drive_param_t *drive_param = &drive_params[drive_num];
		DISK_GEOMETRY *geo = &drive_param->geometry;
		char dev[64];
		my_snprintf(dev, sizeof(dev), "\\\\.\\%c:", 'A' + drive_num);
		
		HANDLE hFile = CreateFileA(dev, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, NULL);
		if(hFile == INVALID_HANDLE_VALUE) {
			CPU_AH = 0xff; // sense operation failed (hard disk)
			CPU_AL = 0x00;
			CPU_SET_C_FLAG(1);
		} else {
			UINT32 sector_num = CPU_AL;
			UINT32 cylinder = CPU_CH | ((CPU_CL & 0xc0) << 2);
			UINT32 head = CPU_DH;
			UINT32 sector = CPU_CL & 0x3f;
			UINT32 top_sector = ((cylinder * drive_param->head_num() + head) * geo->SectorsPerTrack) + sector - 1;
			UINT32 buffer_addr = CPU_ES_BASE + CPU_BX;
			DWORD dwSize;
			// buffer address must be page-aligned to a 4KB boundary
			UINT8 *tmp_buffer = (UINT8 *)VirtualAlloc(NULL, sector_num * geo->BytesPerSector, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
			
			if(tmp_buffer != NULL) {
//				if(DeviceIoControl(hFile, FSCTL_LOCK_VOLUME, NULL, 0, NULL, 0, &dwSize, NULL) == 0) {
//					CPU_AH = 0xff; // sense operation failed (hard disk)
//					CPU_SET_C_FLAG(1);
//				} else 
				if(SetFilePointer(hFile, top_sector * geo->BytesPerSector, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
					CPU_AH = 0x04; // sector not found/read error
					CPU_AL = 0x00;
					CPU_SET_C_FLAG(1);
				} else if(ReadFile(hFile, tmp_buffer, sector_num * geo->BytesPerSector, &dwSize, NULL) == 0) {
					CPU_AH = 0x04; // sector not found/read error
					CPU_AL = 0x00;
					CPU_SET_C_FLAG(1);
				} else if(memcmp(mem + buffer_addr, tmp_buffer, sector_num * geo->BytesPerSector) != 0) {
					CPU_AH = 0x05; // data did not verify correctly (TI Professional PC)
					CPU_AL = 0x00;
					CPU_SET_C_FLAG(1);
				} else {
					CPU_AH = 0x00; // successful completion
				}
				VirtualFree(tmp_buffer, 0, MEM_RELEASE);
			} else {
				CPU_AH = 0x20; // controller failure
				CPU_AL = 0x00;
				CPU_SET_C_FLAG(1);
			}
			CloseHandle(hFile);
		}
	}
}

inline void pcbios_int_13h_08h()
{
	int drive_num = (CPU_DL & 0x80) ? ((CPU_DL & 0x7f) + 2) : (CPU_DL < 2) ? CPU_DL : -1;
	
	if(!(drive_num >= 0 && drive_num < 26)) {
		CPU_AH = 0x01; // invalid function in AH
		CPU_SET_C_FLAG(1);
	} else {
		if(!pcbios_update_drive_param(drive_num, 1)) {
			CPU_AX = CPU_BX = CPU_CX = 0x0000;
		} else {
			drive_param_t *drive_param = &drive_params[drive_num];
			DISK_GEOMETRY *geo = &drive_param->geometry;
			
			CPU_AX = 0x0000;
			switch(geo->MediaType) {
			case F5_360_512:
			case F5_320_512:
			case F5_320_1024:
			case F5_180_512:
			case F5_160_512:
				CPU_BX = 0x01; // 320K/360K disk
				break;
			case F5_1Pt2_512:
			case F3_1Pt2_512:
			case F3_1Pt23_1024:
			case F5_1Pt23_1024:
				CPU_BX = 0x02; // 1.2M disk
				break;
			case F3_720_512:
			case F3_640_512:
			case F5_640_512:
			case F5_720_512:
				CPU_BX = 0x03; // 720K disk
				break;
			case F3_1Pt44_512:
				CPU_BX = 0x04; // 1.44M disk
				break;
			case F3_2Pt88_512:
				CPU_BX = 0x06; // 2.88M disk
				break;
			case RemovableMedia:
				CPU_BX = 0x10; // ATAPI Removable Media Device
				break;
			default:
				CPU_BX = 0x00; // unknown
				break;
			}
			int cyl = (geo->Cylinders.QuadPart > 0) ? (geo->Cylinders.QuadPart - 1) : 0;
			if(cyl > 0x3ff) cyl = 0x3ff;
			int sec = (geo->SectorsPerTrack > 0x3f) ? 0x3f : geo->SectorsPerTrack;
			CPU_CH = cyl & 0xff;
			CPU_CL = (sec & 0x3f) | ((cyl >> 2) & 0xC0);
			CPU_DH = drive_param->head_num() - 1;
		}
		if(CPU_DL & 0x80) {
			CPU_DL = mem[0x475];
		} else {
			UINT16 equip = *(UINT16 *)(mem + 0x410);
			if(equip & 0x0001) {
				CPU_DL = ((equip >> 6) & 0x03) + 1;
			} else {
				CPU_DL = 0;
			}
			// drive parameter table (floppies only)
			CPU_ES = CPU_DI = 0x0000;
		}
	}
}

inline void pcbios_int_13h_10h()
{
	int drive_num = (CPU_DL & 0x80) ? ((CPU_DL & 0x7f) + 2) : (CPU_DL < 2) ? CPU_DL : -1;
	
	if(!(drive_num >= 0 && drive_num < 26) || !pcbios_update_drive_param(drive_num, 1)) {
		if(CPU_DL & 0x80) {
			CPU_AH = 0xaa; // drive not ready (hard disk)
		} else {
			CPU_AH = 0x80; // timeout (not ready)
		}
		CPU_SET_C_FLAG(1);
	} else {
		CPU_AH = 0x00; // successful completion
	}
}

inline void pcbios_int_13h_15h()
{
	int drive_num = (CPU_DL & 0x80) ? ((CPU_DL & 0x7f) + 2) : (CPU_DL < 2) ? CPU_DL : -1;
	
	if(!(drive_num >= 0 && drive_num < 26)) {
		CPU_AH = 0x01; // no such drive
		CPU_SET_C_FLAG(1);
	} else if(!pcbios_update_drive_param(drive_num, 1)) {
		CPU_AH = 0x00; // drive inactive
		CPU_CX = CPU_DX = 0x0000;
	} else {
		drive_param_t *drive_param = &drive_params[drive_num];
		DISK_GEOMETRY *geo = &drive_param->geometry;
		
		if(CPU_DL & 0x80) {
			CPU_AH = 0x03; // hard disk
			UINT64 length = geo->BytesPerSector;
			length *= geo->SectorsPerTrack;
			length *= geo->TracksPerCylinder;
			length *= geo->Cylinders.QuadPart;
			length /= 512;
			if((length >> 32) != 0) {
				CPU_CX = CPU_DX = 0xffff;
			} else {
				CPU_DX = length & 0xffff;
				CPU_CX = length >> 16;
			}
		} else {
			switch(geo->MediaType) {
			case F5_360_512:
			case F5_320_512:
			case F5_320_1024:
			case F5_180_512:
			case F5_160_512:
				CPU_AH = 0x01; // 2D
				break;
			default:
				CPU_AH = 0x02; // 2DD/2HD (or other removable drive) with change-line support
				break;
			}
		}
	}
}

inline void pcbios_int_13h_41h()
{
	if(CPU_BX == 0x55aa) {
		// IBM/MS INT 13 Extensions is not installed
		CPU_AH = 0x01;
		CPU_SET_C_FLAG(1);
	} else {
		unimplemented_13h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x13, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x01;
		CPU_SET_C_FLAG(1);
	}
}

inline void pcbios_int_14h_00h()
{
	if(CPU_DX < 4) {
#ifdef SUPPORT_FOSSIL
		static const unsigned int fossil_rate[] = {19200, 38400, 300, 600, 1200, 2400, 4800, 9600};
#endif
		static const unsigned int rate[] = {110, 150, 300, 600, 1200, 2400, 4800, 9600};
		UINT8 selector = sio_read(CPU_DX, 3);
		selector &= ~0x3f;
		selector |= CPU_AL & 0x1f;
		UINT16 divisor;
#ifdef SUPPORT_FOSSIL
		if(sio[CPU_DX].fossil) {
			divisor = 115200 / fossil_rate[CPU_AL >> 5];
		} else
#endif
		divisor = 115200 / rate[CPU_AL >> 5];
		sio_write(CPU_DX, 3, selector | 0x80);
		sio_write(CPU_DX, 0, divisor & 0xff);
		sio_write(CPU_DX, 1, divisor >> 8);
		sio_write(CPU_DX, 3, selector & ~0x80);
		sio_write(CPU_DX, 1, 0); // disable interrupts
		sio_write(CPU_DX, 3, selector);
		CPU_AH = sio_read(CPU_DX, 5);
		CPU_AL = sio_read(CPU_DX, 6);
#ifdef SUPPORT_FOSSIL
		if(sio[CPU_DX].fossil) {
			CPU_AH = (CPU_AH & 0x7f);
			CPU_AL = (CPU_AL & 0x80) | 0x08;
		}
#endif
	} else {
		CPU_AH = 0x80;
	}
}

inline void pcbios_int_14h_01h()
{
	if(CPU_DX < 4) {
#ifdef SUPPORT_FOSSIL
		if(sio[CPU_DX].fossil) {
			if(sio_port_number[CPU_DX] == 0) {
				CPU_AH = 0x60; // THRE | TSRE
				CPU_AL = (sio_read(CPU_DX, 6) & 0x80) | 0x08;
				return;
			}
			// wait until send buffer is not full (no timeout in FOSSIL spec, or keep safety loop)
			while(!msdos_exit) {
				bool full = true;
				EnterCriticalSection(&sio_mt[CPU_DX].csSendData);
				if(sio[CPU_DX].send_buffer != NULL && !sio[CPU_DX].send_buffer_full()) {
					sio[CPU_DX].send_buffer->write(CPU_AL);
					sio[CPU_DX].line_stat_buf &= ~0x60;
					full = false;
				}
				LeaveCriticalSection(&sio_mt[CPU_DX].csSendData);
				if(!full) {
					if(sio[CPU_DX].irq_enable & 0x02) {
						sio_update_irq(CPU_DX);
					}
					break;
				}
				if(sio[CPU_DX].ctrl_c_check && msdos_check_ctrl_break()) {
					ctrl_break_detected = ctrl_break_pressed = ctrl_c_detected = ctrl_c_pressed = false;
					CPU_AL = 0x00;
					CPU_AH = 0x80;
					return;
				}
				Sleep(0);
			}
			CPU_AH = (sio_read(CPU_DX, 5) & 0x7f);
			CPU_AL = (sio_read(CPU_DX, 6) & 0x80) | 0x08;
			return;
		}
#endif
		// set dtr and rts
		UINT8 modem_ctrl = sio_read(CPU_DX, 4);
		if((modem_ctrl & 0x03) != 0x03) {
			sio_write(CPU_DX, 4, modem_ctrl | 0x03);
		}
		// wait until dsr and cts are set
		DWORD timeout = timeGetTime() + max(1, *(UINT8 *)(mem + 0x47c + CPU_DX)) * 1000;
		while(((CPU_AH = sio_read(CPU_DX, 6)) & 0x30) != 0x30 && timeGetTime() < timeout) {
			Sleep(0);
		}
		if((CPU_AH & 0x30) == 0x30) {
			// wait until send buffer is not full
			while(!msdos_exit && ((CPU_AH = sio_read(CPU_DX, 5)) & 0x20) != 0x20 && timeGetTime() < timeout) {
				Sleep(0);
			}
			if((CPU_AH & 0x20) == 0x20) {
				UINT8 selector = sio_read(CPU_DX, 3);
				sio_write(CPU_DX, 3, selector & ~0x80);
				sio_write(CPU_DX, 0, CPU_AL);
				sio_write(CPU_DX, 3, selector);
			} else {
				EnterCriticalSection(&sio_mt[CPU_DX].csLineStat);
				sio[CPU_DX].line_stat_err |= 0x80;
				LeaveCriticalSection(&sio_mt[CPU_DX].csLineStat);
				CPU_AH |= 0x80;
			}
		} else {
			CPU_AH |= 0x80;
		}
	} else {
		CPU_AH = 0x80;
	}
}

inline void pcbios_int_14h_02h()
{
	if(CPU_DX < 4) {
#ifdef SUPPORT_FOSSIL
		if(sio[CPU_DX].fossil) {
			// wait until recv buffer is not empty (blocking)
			while(!msdos_exit && (sio_read(CPU_DX, 5) & 0x01) != 0x01) {
				if(sio_port_number[CPU_DX] == 0 || sio[CPU_DX].ctrl_c_check) {
					if(msdos_check_ctrl_break()) {
						ctrl_break_detected = ctrl_break_pressed = ctrl_c_detected = ctrl_c_pressed = false;
						CPU_AL = 0x00;
						CPU_AH = 0x80;
						return;
					}
				}
				Sleep(0);
			}
			UINT8 selector = sio_read(CPU_DX, 3);
			sio_write(CPU_DX, 3, selector & ~0x80);
			CPU_AL = sio_read(CPU_DX, 0);
			sio_write(CPU_DX, 3, selector);
			CPU_AH = 0x00;
			return;
		}
#endif
		// set dtr and clear rts
		UINT8 modem_ctrl = sio_read(CPU_DX, 4);
		if((modem_ctrl & 0x03) != 0x01) {
			sio_write(CPU_DX, 4, (modem_ctrl & ~0x03) | 0x01);
		}
		// wait until dsr is set
		DWORD timeout = timeGetTime() + max(1, *(UINT8 *)(mem + 0x47c + CPU_DX)) * 1000;
		while(((CPU_AH = sio_read(CPU_DX, 6)) & 0x20) != 0x20 && timeGetTime() < timeout) {
			Sleep(0);
		}
		if((CPU_AH & 0x20) == 0x20) {
			// wait until recv buffer is not empty
			while(!msdos_exit && ((CPU_AH = sio_read(CPU_DX, 5)) & 0x01) != 0x01 && timeGetTime() < timeout) {
				Sleep(0);
			}
			if((CPU_AH & 0x01) == 0x01) {
				UINT8 selector = sio_read(CPU_DX, 3);
				sio_write(CPU_DX, 3, selector & ~0x80);
				CPU_AL = sio_read(CPU_DX, 0);
				sio_write(CPU_DX, 3, selector);
				CPU_AH &= 0x1e;
			} else {
				EnterCriticalSection(&sio_mt[CPU_DX].csLineStat);
				sio[CPU_DX].line_stat_err |= 0x80;
				LeaveCriticalSection(&sio_mt[CPU_DX].csLineStat);
				CPU_AH |= 0x80;
			}
		} else {
			CPU_AH |= 0x80;
		}
	} else {
		CPU_AH = 0x80;
	}
}

inline void pcbios_int_14h_03h()
{
	if(CPU_DX < 4) {
		CPU_AH = sio_read(CPU_DX, 5);
		CPU_AL = sio_read(CPU_DX, 6);
#ifdef SUPPORT_FOSSIL
		if(sio[CPU_DX].fossil) {
			CPU_AH = (CPU_AH & 0x7f);
			CPU_AL = (CPU_AL & 0x80) | 0x08;
		}
#endif
	} else {
		CPU_AH = 0x80;
	}
}

inline void pcbios_int_14h_04h()
{
	if(CPU_DX < 4) {
#ifdef SUPPORT_FOSSIL
		if(CPU_BX == 0x4f50/* && sio_port_number[CPU_DX] != 0*/) {
			UINT8 mode = sio_read(CPU_DX, 4);
			mode |= 0x01; // raise DTR
			sio_write(CPU_DX, 4, mode);
			CPU_AX = 0x1954;
			CPU_BL = 0x1b;
			CPU_BH = 0x05;
			sio[CPU_DX].fossil = true;
			sio[CPU_DX].flow_ctrl = 0x00;
			sio[CPU_DX].prev_flow_ctrl = 0x00;
			sio[CPU_DX].ctrl_c_check = false;
			sio[CPU_DX].tx_disabled = false;
			return;
		}
#endif
		UINT8 selector = sio_read(CPU_DX, 3);
		if(CPU_CH <= 0x03) {
			selector = (selector & ~0x03) | CPU_CH;
		}
		if(CPU_BL == 0x00) {
			selector &= ~0x04;
		} else if(CPU_BL == 0x01) {
			selector |= 0x04;
		}
		if(CPU_BH == 0x00) {
			selector = (selector & ~0x38) | 0x00;
		} else if(CPU_BH == 0x01) {
			selector = (selector & ~0x38) | 0x08;
		} else if(CPU_BH == 0x02) {
			selector = (selector & ~0x38) | 0x18;
		} else if(CPU_BH == 0x03) {
			selector = (selector & ~0x38) | 0x28;
		} else if(CPU_BH == 0x04) {
			selector = (selector & ~0x38) | 0x38;
		}
		if(CPU_AL == 0x00) {
			selector |= 0x40;
		} else if(CPU_AL == 0x01) {
			selector &= ~0x40;
		}
		if(CPU_CL <= 0x0b) {
			static const unsigned int rate[] = {110, 150, 300, 600, 1200, 2400, 4800, 9600, 19200, 38400, 57600, 115200};
			UINT16 divisor = 115200 / rate[CPU_CL];
			sio_write(CPU_DX, 3, selector | 0x80);
			sio_write(CPU_DX, 0, divisor & 0xff);
			sio_write(CPU_DX, 1, divisor >> 8);
		}
		sio_write(CPU_DX, 3, selector);
		CPU_AH = sio_read(CPU_DX, 5);
		CPU_AL = sio_read(CPU_DX, 6);
	} else {
		CPU_AH = 0x80;
	}
}

inline void pcbios_int_14h_05h()
{
	if(CPU_DX < 4) {
#ifdef SUPPORT_FOSSIL
		if(sio[CPU_DX].fossil) {
			sio[CPU_DX].fossil = false;
			sio[CPU_DX].flow_ctrl = 0x00;
			sio[CPU_DX].ctrl_c_check = false;
			sio[CPU_DX].tx_disabled = false;
			return;
		}
#endif
		if(CPU_AL == 0x00) {
			CPU_BL = sio_read(CPU_DX, 4);
			CPU_AH = sio_read(CPU_DX, 5);
			CPU_AL = sio_read(CPU_DX, 6);
		} else if(CPU_AL == 0x01) {
			sio_write(CPU_DX, 4, CPU_BL);
			CPU_AH = sio_read(CPU_DX, 5);
			CPU_AL = sio_read(CPU_DX, 6);
		} else {
			unimplemented_14h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x14, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		}
	} else {
		CPU_AH = 0x80;
	}
}

#ifdef SUPPORT_FOSSIL
inline void pcbios_int_14h_06h()
{
	if(CPU_DX < 4/* && sio[CPU_DX].fossil*/) {
		UINT8 mode = sio_read(CPU_DX, 4);
		if(CPU_AL) {
			mode |=  0x01;	// raise DTR
		} else {
			mode &= ~0x01;	// lower DTR
		}
		sio_write(CPU_DX, 4, mode);
	}
}

inline void pcbios_int_14h_07h()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		CPU_AL = 0x1c;	// timer tick interrupt vector
		CPU_AH = 18;	// ticks per second (~18.2 Hz)
		CPU_DX = 55;	// milliseconds per tick (~54.925 ms)
	}
}

inline void pcbios_int_14h_08h()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		sio_wait_sending_complete(CPU_DX);
	}
}

inline void pcbios_int_14h_09h()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		EnterCriticalSection(&sio_mt[CPU_DX].csSendData);
		if(sio[CPU_DX].send_buffer != NULL) {
			sio[CPU_DX].send_buffer->clear();
		}
		sio[CPU_DX].line_stat_buf |= 0x60;
		LeaveCriticalSection(&sio_mt[CPU_DX].csSendData);
		sio_update_irq(CPU_DX);
	}
}

inline void pcbios_int_14h_0ah()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		EnterCriticalSection(&sio_mt[CPU_DX].csRecvData);
		if(sio[CPU_DX].recv_buffer != NULL) {
			sio[CPU_DX].recv_buffer->clear();
		}
		sio[CPU_DX].line_stat_buf &= ~0x01;
		LeaveCriticalSection(&sio_mt[CPU_DX].csRecvData);
		sio_update_irq(CPU_DX);
	}
}

inline void pcbios_int_14h_0bh()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		if(sio_port_number[CPU_DX] == 0) {
			CPU_AX = 0x0001;
			return;
		}
		bool sent = false;
		EnterCriticalSection(&sio_mt[CPU_DX].csSendData);
		if(sio[CPU_DX].send_buffer != NULL && !sio[CPU_DX].send_buffer_full()) {
			sio[CPU_DX].send_buffer->write(CPU_AL);
			sio[CPU_DX].line_stat_buf &= ~0x60;
			sent = true;
		}
		LeaveCriticalSection(&sio_mt[CPU_DX].csSendData);
		
		if(sent) {
			if(sio[CPU_DX].irq_enable & 0x02) {
				sio_update_irq(CPU_DX);
			}
			CPU_AX = 0x0001;
		} else {
			CPU_AX = 0x0000;
		}
	}
}

inline void pcbios_int_14h_0ch()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		EnterCriticalSection(&sio_mt[CPU_DX].csRecvData);
		if(sio[CPU_DX].recv_buffer != NULL && !sio[CPU_DX].recv_buffer->empty()) {
			CPU_AX = sio[CPU_DX].recv_buffer->read_not_remove(0) & 0xff;
		} else {
			CPU_AX = 0xffff;
		}
		LeaveCriticalSection(&sio_mt[CPU_DX].csRecvData);
	}
}

inline void pcbios_int_16h_00h();
inline void pcbios_int_16h_01h();

inline void pcbios_int_14h_0dh()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		UINT8 z_flag = (UINT8)CPU_Z_FLAG;
		pcbios_int_16h_01h();
		if(!CPU_Z_FLAG) {
			CPU_AH = 0x00;
			pcbios_int_16h_00h();
		} else {
			CPU_AX = 0xffff;
		}
		CPU_SET_Z_FLAG(z_flag);
	}
}

inline void pcbios_int_14h_0eh()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		CPU_AH = 0x00;
		pcbios_int_16h_00h();
	}
}

inline void pcbios_int_14h_0fh()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		EnterCriticalSection(&sio_mt[CPU_DX].csLineCtrl);
		sio[CPU_DX].flow_ctrl = CPU_AL & 0x0f;
		LeaveCriticalSection(&sio_mt[CPU_DX].csLineCtrl);
	}
}

inline void pcbios_int_14h_10h()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		EnterCriticalSection(&sio_mt[CPU_DX].csLineCtrl);
		sio[CPU_DX].ctrl_c_check = ((CPU_AL & 0x01) != 0);
		sio[CPU_DX].tx_disabled  = ((CPU_AL & 0x02) == 0);
		LeaveCriticalSection(&sio_mt[CPU_DX].csLineCtrl);
	}
}

inline void pcbios_int_14h_11h()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		UINT8 bh = CPU_BH;
		CPU_BH = mem[0x462];
		pcbios_int_10h_02h();
		CPU_BH = bh;
	}
}

inline void pcbios_int_14h_12h()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		UINT8  bh = CPU_BH;
		UINT16 cx = CPU_CX;
		CPU_BH = mem[0x462];
		pcbios_int_10h_03h();
		CPU_BH = bh;
		CPU_CX = cx;
	}
}

inline void pcbios_int_14h_13h()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		msdos_putch_noredir(CPU_AL, 0x21, 0x02);
	}
}

inline void pcbios_int_14h_14h()
{
	// Enable/Disable Watchdog is not implemented because we shouldn't reboot the host PC :-(
}

inline void pcbios_int_14h_15h()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		if(!restore_console_size) {
			change_console_size(scr_width, scr_height);
		}
		pcbios_int_10h_0eh();
	}
}

inline void pcbios_int_14h_16h()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		int found = 0, empty = 0;
		for(int i = 0, ofs = FOSSIL_TOP + 0x0a; i < 4; i++, ofs += 5) {
			if(mem[ofs] != 0x9a) {
				empty = ofs;
			} else if(*(UINT16 *)(mem + ofs + 1) == CPU_DX && *(UINT16 *)(mem + ofs + 3) == CPU_ES) {
				found = ofs;
			}
		}
		if(CPU_AL == 0x00) {
			if(found) {
				mem[found] = mem[found + 1] = mem[found + 2] = mem[found + 3] = mem[found + 4] = 0x90; // nop
				CPU_AX = 0x0000;
			} else {
				CPU_AX = 0x0001;
			}
		} else if(CPU_AL == 0x01) {
			if(found) {
				CPU_AX = 0x0000;
			} else if(empty) {
				mem[empty] = 0x9a; // call far
				*(UINT16 *)(mem + empty + 1) = CPU_DX;
				*(UINT16 *)(mem + empty + 3) = CPU_ES;
				CPU_AX = 0x0000;
			} else {
				CPU_AX = 0x0001;
			}
		} else {
			CPU_AX = 0x0001;
		}
	}
}

inline void pcbios_int_14h_17h()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		// exit MS-DOS Player instead of Reboot System
		msdos_stat |= REQ_EXIT;
	}
}

inline void pcbios_int_14h_18h()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		UINT16 count = 0;
		UINT32 dest_addr = CPU_ES_BASE + CPU_DI;
		
		EnterCriticalSection(&sio_mt[CPU_DX].csRecvData);
		if(sio[CPU_DX].recv_buffer != NULL) {
			while(count < CPU_CX && !sio[CPU_DX].recv_buffer->empty()) {
				UINT8 data = (UINT8)sio[CPU_DX].recv_buffer->read();
				write_byte(dest_addr + count, data);
				count++;
			}
			if(sio[CPU_DX].recv_buffer->empty()) {
				sio[CPU_DX].line_stat_buf &= ~0x01;
			} else {
				sio[CPU_DX].line_stat_buf |=  0x01;
			}
		}
		LeaveCriticalSection(&sio_mt[CPU_DX].csRecvData);
		
		if(sio[CPU_DX].irq_enable & 0x01) {
			sio_update_irq(CPU_DX);
		}
		CPU_AX = count;
	}
}

inline void pcbios_int_14h_19h()
{
	if(CPU_DX < 4 && sio[CPU_DX].fossil) {
		UINT16 count = 0;
		UINT32 src_addr = CPU_ES_BASE + CPU_DI;
		
		if(sio_port_number[CPU_DX] == 0) {
			CPU_AX = CPU_CX;
			return;
		}
		EnterCriticalSection(&sio_mt[CPU_DX].csSendData);
		if(sio[CPU_DX].send_buffer != NULL) {
			while(count < CPU_CX && !sio[CPU_DX].send_buffer_full()) {
				UINT8 data = (UINT8)read_byte(src_addr + count);
				sio[CPU_DX].send_buffer->write(data);
				count++;
			}
			if(count > 0) {
				sio[CPU_DX].line_stat_buf &= ~0x60;
			}
		}
		LeaveCriticalSection(&sio_mt[CPU_DX].csSendData);
		
		if(count > 0 && (sio[CPU_DX].irq_enable & 0x02)) {
			sio_update_irq(CPU_DX);
		}
		CPU_AX = count;
	}
}

inline void pcbios_int_14h_1ah()
{
	if(CPU_DX < 4/* && sio[CPU_DX].fossil*/) {
		UINT8 selector = sio_read(CPU_DX, 3);
		if(CPU_AL) {
			selector |=  0x40;	// start sending break
		} else {
			selector &= ~0x40;	// stop sending break
		}
		sio_write(CPU_DX, 3, selector);
	}
}

inline void pcbios_int_14h_1bh()
{
	if((CPU_DX < 4 && sio[CPU_DX].fossil) || (CPU_DX == 0x00ff && (sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil))) {
		int ch = (CPU_DX < 4) ? CPU_DX : 0;
		
		UINT8 baud_code = 0; // default 19200
		if(sio[ch].divisor.w != 0) {
			DWORD baud = 115200 / sio[ch].divisor.w;
			if(baud >= 38400) {
				baud_code = 1;
			} else if(baud >= 19200){
				baud_code = 0;
			} else if(baud >= 9600) {
				baud_code = 7;
			} else if(baud >= 4800) {
				baud_code = 6;
			} else if(baud >= 2400) {
				baud_code = 5;
			} else if(baud >= 1200) {
				baud_code = 4;
			} else if(baud >= 600) {
				baud_code = 3;
			} else {
				baud_code = 2;
			}
		}
		
		UINT16 recv_free = 0;
		EnterCriticalSection(&sio_mt[ch].csRecvData);
		if(sio[ch].recv_buffer != NULL) {
			recv_free = (UINT16)min(sio[ch].recv_buffer->remain(), 0xffff);
		}
		LeaveCriticalSection(&sio_mt[ch].csRecvData);
		
		UINT16 send_free = 0;
		EnterCriticalSection(&sio_mt[ch].csSendData);
		if(sio[ch].send_buffer != NULL) {
			send_free = (UINT16)min(sio[ch].send_buffer->remain(), 0xffff);
		}
		LeaveCriticalSection(&sio_mt[ch].csSendData);
		
		UINT8 info[19] = {0};
		*(UINT16 *)(info + 0x00) = 19;
		*(UINT8  *)(info + 0x02) = 5;
		*(UINT8  *)(info + 0x03) = 0;
		*(UINT16 *)(info + 0x04) = 0x1f;
		*(UINT16 *)(info + 0x06) = FOSSIL_TOP >> 4;
		*(UINT16 *)(info + 0x08) = SIO_BUFFER_SIZE;
		*(UINT16 *)(info + 0x0a) = recv_free;
		*(UINT16 *)(info + 0x0c) = SIO_BUFFER_SIZE;
		*(UINT16 *)(info + 0x0e) = send_free;
		*(UINT8  *)(info + 0x10) = mem[0x44a];
		*(UINT8  *)(info + 0x11) = mem[0x484] + 1;
		*(UINT8  *)(info + 0x12) = baud_code;
		
		DWORD length = min(CPU_CX, sizeof(info));
		CPU_AX = length;
		memcpy(mem + CPU_ES_BASE + CPU_DI, info, length);
	}
}

inline void pcbios_int_14h_7eh()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		CPU_BL = CPU_AL;
		CPU_AX = 0x1954;
		CPU_DH = 0x00; // failed
	}
}

inline void pcbios_int_14h_7fh()
{
	if(sio[0].fossil || sio[1].fossil || sio[2].fossil || sio[3].fossil) {
		CPU_BL = CPU_AL;
		CPU_AX = 0x1954;
		CPU_DH = 0x00; // failed
	}
}
#endif

inline void pcbios_int_15h_23h()
{
	switch(CPU_AL) {
	case 0x00:
		CPU_CL = cmos_read(0x2d);
		CPU_CH = cmos_read(0x2e);
		break;
	case 0x01:
		cmos_write(0x2d, CPU_CL);
		cmos_write(0x2e, CPU_CH);
		break;
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_15h_24h()
{
	switch(CPU_AL) {
	case 0x00:
		CPU_A20_LINE(0);
		CPU_AH = 0;
		break;
	case 0x01:
		CPU_A20_LINE(1);
		CPU_AH = 0;
		break;
	case 0x02:
		CPU_AH = 0;
		CPU_AL = (CPU_ADRSMASK >> 20) & 1;
		CPU_CX = 0;
		break;
	case 0x03:
		CPU_AX = 0;
		CPU_BX = 0;
		break;
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_15h_49h()
{
	CPU_AH = 0x00;
	CPU_BL = 0x00; // DOS/V
//	CPU_BL = 0x01; // standard DBCS DOS (hardware DBCS support)
}

inline void pcbios_int_15h_50h()
{
	switch(CPU_AL) {
	case 0x00:
	case 0x01:
		if(CPU_BH != 0x00 && CPU_BH != 0x01) {
			CPU_AH = 0x01; // invalid font type in bh
			CPU_SET_C_FLAG(1);
		} else if(CPU_BL != 0x00) {
			CPU_AH = 0x02; // bl not zero
			CPU_SET_C_FLAG(1);
		} else if(CPU_BP != 0 && CPU_BP != 437 && CPU_BP != 932 && CPU_BP != 934 && CPU_BP != 936 && CPU_BP != 938) {
			CPU_AH = 0x04; // invalid code page
			CPU_SET_C_FLAG(1);
		} else if(CPU_AL == 0x01) {
			CPU_AH = 0x06; // font is read only
			CPU_SET_C_FLAG(1);
		} else {
			// dummy font read routine is at DUMMY_TOP + DUMMY_READ_FONT_IMG
			CPU_LOAD_SREG(CPU_ES_INDEX, DUMMY_TOP >> 4);
			CPU_BX = DUMMY_READ_FONT_IMG;
			CPU_AH = 0x00; // success
		}
		break;
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_15h_53h()
{
	switch(CPU_AL) {
	case 0x00:
		// APM is not installed
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_15h_84h()
{
	// joystick support (from DOSBox)
	switch(CPU_DX) {
	case 0x00:
		CPU_AX = 0x00f0;
		CPU_DX = 0x0201;
		CPU_SET_C_FLAG(1);
		break;
	case 0x01:
		CPU_AX = CPU_BX = CPU_CX = CPU_DX = 0x0000;
		CPU_SET_C_FLAG(1);
		break;
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	}
}

DWORD WINAPI pcbios_int_15h_86h_thread(LPVOID)
{
	UINT32 usec = (CPU_CX_in_service << 16) | CPU_DX_in_service;
	UINT32 msec = usec / 1000;
	
	while(msec && !msdos_exit) {
		UINT32 tmp = min(msec, 100);
		if(msec - tmp < 10) {
			tmp = msec;
		}
		Sleep(tmp);
		msec -= tmp;
	}
	
	service_exit = true;
	return(0);
}

inline void pcbios_int_15h_86h()
{
	if(!(CPU_CX == 0 && CPU_DX == 0)) {
		if(use_service_thread && !in_service && !in_service_29h) {
			start_service_loop(pcbios_int_15h_86h_thread);
		} else {
			prepare_service_loop();
			pcbios_int_15h_86h_thread(NULL);
			cleanup_service_loop();
			REQUEST_HARDWRE_UPDATE();
		}
	}
}

inline void pcbios_int_15h_87h()
{
	// copy extended memory (from DOSBox)
	int len = CPU_CX * 2;
	int ofs = CPU_ES_BASE + CPU_SI;
#if defined(HAS_I386)
	int src = (*(UINT32 *)(mem + ofs + 0x12) & 0xffffff) + ((UINT32)mem[ofs + 0x16] << 24);
	int dst = (*(UINT32 *)(mem + ofs + 0x1a) & 0xffffff) + ((UINT32)mem[ofs + 0x1e] << 24);
#else
	int src = (*(UINT32 *)(mem + ofs + 0x12) & 0xffffff); // + ((UINT32)mem[ofs + 0x16] << 24);
	int dst = (*(UINT32 *)(mem + ofs + 0x1a) & 0xffffff); // + ((UINT32)mem[ofs + 0x1e] << 24);
#endif
	memmove(mem + dst, mem + src, len);
//	CPU_AH = 0x00;
	CPU_AX = 0x00; // from DOSBox
}

inline void pcbios_int_15h_88h()
{
	if(support_ems) {
		CPU_AX = 0x00; // from DOSBox
	} else {
		CPU_AX = ((min(MAX_MEM, 0x4000000) - 0x100000) >> 10);
	}
}

inline void pcbios_int_15h_89h()
{
#if defined(HAS_I286) || defined(HAS_I386)
	// switch to protected mode (from DOSBox)
	write_io_byte(0x20, 0x10);	// icw1
	write_io_byte(0x21, CPU_BH);	// icw2
	write_io_byte(0x21, 0x00);	// icw3
//	write_io_byte(0x21, 0xff);
	write_io_byte(0xa0, 0x10);	// icw1
	write_io_byte(0xa1, CPU_BL);	// icw2
	write_io_byte(0xa1, 0x00);	// icw3
//	write_io_byte(0xa1, 0xff);
	CPU_A20_LINE(1);
	CPU_GDTR_LIMIT = *(UINT16 *)(mem + CPU_ES_BASE + CPU_SI + 0x08);
	CPU_GDTR_BASE  = *(UINT32 *)(mem + CPU_ES_BASE + CPU_SI + 0x08 + 0x02) & 0xffffff;
	CPU_IDTR_LIMIT = *(UINT16 *)(mem + CPU_ES_BASE + CPU_SI + 0x10);
	CPU_IDTR_BASE  = *(UINT32 *)(mem + CPU_ES_BASE + CPU_SI + 0x10 + 0x02) & 0xffffff;
#if defined(HAS_I386)
	CPU_SET_CR0(CPU_CR0 | 1);
#else
	CPU_MSW |= 1;
#endif
	CPU_LOAD_SREG(CPU_DS_INDEX, 0x0018);
	CPU_LOAD_SREG(CPU_ES_INDEX, 0x0020);
	CPU_LOAD_SREG(CPU_SS_INDEX, 0x0028);
//	UINT16 offset = *(UINT16 *)(mem + CPU_SS_BASE + CPU_SP);
	CPU_SP += 6; // clear stack of interrupt frame
	UINT32 flags = CPU_EFLAG;
	flags &= ~0x247fd5; // clear CF,PF,AF,ZF,SF,TF,IF,DF,OF,IOPL,NT,AC,ID
	CPU_SET_EFLAG(flags);
	CPU_AX = 0x00;
	CPU_JMP_FAR(0x30, CPU_CX/*offset*/);
#else
	// i86/i186/v30: protected mode is not supported
	CPU_AH = 0x86;
	CPU_SET_C_FLAG(1);
#endif
}

inline void pcbios_int_15h_8ah()
{
	UINT32 size = MAX_MEM - 0x100000;
	CPU_AX = size & 0xffff;
	CPU_DX = size >> 16;
}

inline void pcbios_int_15h_c0h()
{
	CPU_LOAD_SREG(CPU_ES_INDEX, BIOS_TOP >> 4);
	CPU_BX = 0xac;
}

#ifdef EXT_BIOS_TOP
inline void pcbios_int_15h_c1h()
{
	CPU_LOAD_SREG(CPU_ES_INDEX, EXT_BIOS_TOP >> 4);
}
#endif

void pcbios_read_from_ps2_mouse(UINT16 *data_1st, UINT16 *data_2nd, UINT16 *data_3rd)
{
	// from DOSBox DoPS2Callback()
	UINT16 mdat = 0x08;
	INT16 xdiff = mouse.position.x - mouse.prev_position.x;
	INT16 ydiff = mouse.prev_position.y - mouse.position.y;
	
#if 1
	if(xdiff > +16) xdiff = +16;
	if(xdiff < -16) xdiff = -16;
	if(ydiff > +16) ydiff = +16;
	if(ydiff < -16) ydiff = -16;
#endif
	
	if(mouse.buttons[0].status) {
		mdat |= 0x01;
	}
	if(mouse.buttons[1].status) {
		mdat |= 0x02;
	}
	mouse.prev_position.x = mouse.position.x;
	mouse.prev_position.y = mouse.position.y;
	
	if((xdiff > 0xff) || (xdiff < -0xff)) {
		mdat |= 0x40;	// x overflow
	}
	if((ydiff > 0xff) || (ydiff < -0xff)) {
		mdat |= 0x80;	// y overflow
	}
	xdiff %= 256;
	ydiff %= 256;
	if(xdiff < 0) {
		xdiff = (0x100 + xdiff);
		mdat |= 0x10;
	}
	if(ydiff < 0) {
		ydiff = (0x100 + ydiff);
		mdat |= 0x20;
	}
	*data_1st = (UINT16)mdat;
	*data_2nd = (UINT16)(xdiff % 256);
	*data_3rd = (UINT16)(ydiff % 256);
}

inline void pcbios_int_15h_c2h()
{
	static UINT8 sampling_rate = 5;
	static UINT8 resolution = 2;
	static UINT8 scaling = 1;
	
	switch(CPU_AL) {
	case 0x00:
		if(CPU_BH == 0x00) {
			if(is_win2k_or_later && (dwConsoleMode & (ENABLE_INSERT_MODE | ENABLE_QUICK_EDIT_MODE))) {
				SetConsoleMode(hConIn, dwConsoleMode | ENABLE_EXTENDED_FLAGS);
			} else {
				SetConsoleMode(hConIn, dwConsoleMode);
			}
			pic[1].imr |= 0x10; // disable IRQ 12
			mouse.enabled_ps2 = false;
			CPU_AH = 0x00; // successful
		} else if(CPU_BH == 0x01) {
			if(is_win2k_or_later) {
				SetConsoleMode(hConIn, (dwConsoleMode | ENABLE_MOUSE_INPUT | ENABLE_EXTENDED_FLAGS) & ~ENABLE_QUICK_EDIT_MODE);
			} else {
				SetConsoleMode(hConIn, (dwConsoleMode & 0x001f) | ENABLE_MOUSE_INPUT);
			}
			pic[1].imr &= ~0x10; // enable IRQ 12
			mouse.enabled_ps2 = true;
			CPU_AH = 0x00; // successful
		} else {
			CPU_AH = 0x01; // invalid function
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01:
		CPU_BH = 0x00; // device id
		CPU_BL = 0xaa; // mouse
	case 0x05:
		if(is_win2k_or_later && (dwConsoleMode & (ENABLE_INSERT_MODE | ENABLE_QUICK_EDIT_MODE))) {
			SetConsoleMode(hConIn, dwConsoleMode | ENABLE_EXTENDED_FLAGS);
		} else {
			SetConsoleMode(hConIn, dwConsoleMode);
		}
		pic[1].imr |= 0x10; // disable IRQ 12
		mouse.enabled_ps2 = false;
		sampling_rate = 5;
		resolution = 2;
		scaling = 1;
		CPU_AH = 0x00; // successful
		break;
	case 0x02:
		sampling_rate = CPU_BH;
		CPU_AH = 0x00; // successful
		break;
	case 0x03:
		resolution = CPU_BH;
		CPU_AH = 0x00; // successful
		break;
	case 0x04:
		CPU_BH = 0x00; // device id
		CPU_AH = 0x00; // successful
		break;
	case 0x06:
		switch(CPU_BH) {
		case 0x00:
			CPU_BL = 0x00;
			if(mouse.buttons[1].status) {
				CPU_BL |= 0x01;
			}
			if(mouse.buttons[0].status) {
				CPU_BL |= 0x04;
			}
			if(scaling == 2) {
				CPU_BL |= 0x10;
			}
			CPU_CL = resolution;
			switch(sampling_rate) {
			case 0:  CPU_DL =  10; break;
			case 1:  CPU_DL =  20; break;
			case 2:  CPU_DL =  40; break;
			case 3:  CPU_DL =  60; break;
			case 4:  CPU_DL =  80; break;
//			case 5:  CPU_DL = 100; break;
			case 6:  CPU_DL = 200; break;
			default: CPU_DL = 100; break;
			}
			CPU_AH = 0x00; // successful
			break;
		case 0x01:
		case 0x02:
			scaling = CPU_BH;
			CPU_AH = 0x00; // successful
			break;
		default:
			unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AH = 0x01; // invalid function
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x07: // set device handler addr
		mouse.call_addr_ps2.w.l = CPU_BX;
		mouse.call_addr_ps2.w.h = CPU_ES;
		CPU_AH = 0x00; // successful
		break;
	case 0x08:
		CPU_AH = 0x00; // successful
		break;
	case 0x09:
		{
			UINT16 data_1st, data_2nd, data_3rd;
			pcbios_read_from_ps2_mouse(&data_1st, &data_2nd, &data_3rd);
			CPU_BL = (UINT8)(data_1st & 0xff);
			CPU_CL = (UINT8)(data_2nd & 0xff);
			CPU_DL = (UINT8)(data_3rd & 0xff);
		}
		CPU_AH = 0x00; // successful
		break;
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
//		CPU_AH = 0x86;
		CPU_AH = 0x01; // invalid function
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_15h_c9h()
{
	CPU_AH = 0x00;
	CPU_CH = cpu_type;
	CPU_CL = cpu_step;
}

inline void pcbios_int_15h_cah()
{
	switch(CPU_AL) {
	case 0x00:
		if(CPU_BL > 0x3f) {
			CPU_AH = 0x03;
			CPU_SET_C_FLAG(1);
		} else if(CPU_BL < 0x0e) {
			CPU_AH = 0x04;
			CPU_SET_C_FLAG(1);
		} else {
			CPU_CL = cmos_read(CPU_BL);
		}
		break;
	case 0x01:
		if(CPU_BL > 0x3f) {
			CPU_AH = 0x03;
			CPU_SET_C_FLAG(1);
		} else if(CPU_BL < 0x0e) {
			CPU_AH = 0x04;
			CPU_SET_C_FLAG(1);
		} else {
			cmos_write(CPU_BL, CPU_CL);
		}
		break;
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_15h_e8h()
{
	switch(CPU_AL) {
	case 0x01:
		CPU_AX = CPU_CX = ((min(MAX_MEM, 0x1000000) - 0x0100000) >> 10);
		CPU_BX = CPU_DX = ((max(MAX_MEM, 0x1000000) - 0x1000000) >> 16);
		break;
#if defined(HAS_I386)
	case 0x20:
		if(CPU_EDX == 0x534d4150 && CPU_ECX >= 20) {
			if(CPU_EBX < 3) {
				UINT32 base = 0, len = 0, type = 0;
				switch(CPU_EBX) {
				case 0:
					base = 0x000000;
					len  = MEMORY_END;
					type = 1;
					break;
				case 1:
					base = DUMMY_TOP;
					len  = 0x100000 - DUMMY_TOP;
					type = 2;
					break;
				case 2:
					base = 0x100000;
					len  = MAX_MEM - 0x100000;
					type = 1;
					break;
				}
				*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 0x00) = base;
				*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 0x04) = 0;
				*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 0x08) = len;
				*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 0x0c) = 0;
				*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 0x10) = type;
				
				if(++CPU_EBX >= 3) {
					CPU_EBX = 0;
				}
				CPU_ECX = 20;
			} else {
				CPU_SET_C_FLAG(1);
			}
			CPU_EAX = 0x534d4150;
			break;
		}
	case 0x81:
		CPU_EAX = CPU_ECX = ((min(MAX_MEM, 0x1000000) - 0x0100000) >> 10);
		CPU_EBX = CPU_EDX = ((max(MAX_MEM, 0x1000000) - 0x1000000) >> 16);
		break;
#endif
	default:
		unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x15, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x86;
		CPU_SET_C_FLAG(1);
		break;
	}
}

bool pcbios_is_key_buffer_empty()
{
	bool ret;
	enter_key_buf_lock();
	ret = *(UINT16 *)(mem + 0x41a) == *(UINT16 *)(mem + 0x41c);
	leave_key_buf_lock();
	return(ret);
}

bool pcbios_is_key_buffer_full()
{
	enter_key_buf_lock();
	// check only key buffer in work area
	UINT16 head = *(UINT16 *)(mem + 0x41a);
	UINT16 tail = *(UINT16 *)(mem + 0x41c);
	UINT16 next = tail + 2;
	if(next >= *(UINT16 *)(mem + 0x482)) {
		next = *(UINT16 *)(mem + 0x480);
	}
	leave_key_buf_lock();
	return(next == head);
}

int pcbios_get_key_buffer_count()
{
	// check only key buffer in work area
	enter_key_buf_lock();
	int head = *(UINT16 *)(mem + 0x41a);
	int tail = *(UINT16 *)(mem + 0x41c);
	if((tail -= head) < 0) {
		tail += *(UINT16 *)(mem + 0x482);
		tail -= *(UINT16 *)(mem + 0x480);
	}
	leave_key_buf_lock();
	return((int)(tail / 2));
}

void pcbios_clear_key_buffer()
{
	enter_key_buf_lock();
	if(kbc_buffer != NULL) {
		kbc_buffer->clear();
	}
	// update key buffer
	*(UINT16 *)(mem + 0x41a) = *(UINT16 *)(mem + 0x41c); // head = tail
	leave_key_buf_lock();
}

bool pcbios_set_key_buffer(UINT8 key_char, UINT8 key_scan)
{
	// update key buffer
	bool ret = true;
	enter_key_buf_lock();
	UINT16 head = *(UINT16 *)(mem + 0x41a);
	UINT16 tail = *(UINT16 *)(mem + 0x41c);
	UINT16 next = tail + 2;
	if(next >= *(UINT16 *)(mem + 0x482)) {
		next = *(UINT16 *)(mem + 0x480);
	}
	if(next != head) {
		*(UINT16 *)(mem + 0x41c) = next;
		mem[0x400 + (tail++)] = key_char;
		mem[0x400 + (tail++)] = key_scan;
	} else {
		ret = false;
	}
	leave_key_buf_lock();
	return(ret);
}

bool pcbios_get_key_buffer(UINT8 *key_char, UINT8 *key_scan)
{
	// update key buffer
	bool ret;
	enter_key_buf_lock();
	UINT16 head = *(UINT16 *)(mem + 0x41a);
	UINT16 tail = *(UINT16 *)(mem + 0x41c);
	UINT16 next = head + 2;
	if(next >= *(UINT16 *)(mem + 0x482)) {
		next = *(UINT16 *)(mem + 0x480);
	}
	if(head != tail) {
		*(UINT16 *)(mem + 0x41a) = next;
		*key_char = mem[0x400 + (head++)];
		*key_scan = mem[0x400 + (head++)];
		ret = true;
	} else {
		*key_char = 0x00;
		*key_scan = 0x00;
		ret = false;
	}
	leave_key_buf_lock();
	return(ret);
}

void set_kbc_buffer(UINT8 key_char, UINT8 key_scan, UINT8 port_data)
{
	if(kbc_buffer != NULL) {
		kbc_buffer->write(key_char | (key_scan << 8) | (port_data << 16));
	}
}

bool pcbios_check_key_buffer(UINT8 *key_char, UINT8 *key_scan)
{
	// do not remove from key buffer
	bool ret;
	enter_key_buf_lock();
	UINT16 head = *(UINT16 *)(mem + 0x41a);
	UINT16 tail = *(UINT16 *)(mem + 0x41c);
	if(head != tail) {
		*key_char = mem[0x400 + (head++)];
		*key_scan = mem[0x400 + (head++)];
		ret = true;
	} else {
		*key_char = 0x00;
		*key_scan = 0x00;
		ret = false;
	}
	leave_key_buf_lock();
	return(ret);
}

bool pcbios_update_key_code(bool wait, bool remove, UINT16 *key)
{
	if(pcbios_is_key_buffer_empty()) {
		if(!console_kbhit()) {
			if(wait) {
				InputSleep(10);
			} else {
				maybe_idle();
			}
		}
	}
	UINT8 key_char, key_scan;
	bool ret;
	if(remove) {
		ret = pcbios_get_key_buffer(&key_char, &key_scan);
	} else {
		ret = pcbios_check_key_buffer(&key_char, &key_scan);
	}
	if(ret) {
		*key  = key_char << 0;
		*key |= key_scan << 8;
	}
	return(ret);
}

DWORD WINAPI pcbios_int_16h_00h_thread(LPVOID)
{
	UINT16 key;
	bool ret = false;
	while(kbc_buffer != NULL && !msdos_exit && !ret) {
		ret = pcbios_update_key_code(true, true, &key);
		if(((key & 0xff) == 0xe0) && !(CPU_AX >> 8)) { // some bioses toss extended keys in this case
			key &= 0xff00;
		}
	}
	CPU_AX_in_service = key;
	service_exit = true;
	return(0);
}

inline void pcbios_int_16h_00h()
{
	UINT16 key;
	bool ret;
	do {
		ret = pcbios_update_key_code(false, true, &key);
		if(!ret) break;
		if(((key & 0xff) == 0xe0) && !(CPU_AX >> 8)) {
			key &= 0xff00;
		}
	} while(!ret);
	if(!ret) {
		if(use_service_thread && !in_service && !in_service_29h) {
			start_service_loop(pcbios_int_16h_00h_thread);
		} else {
			prepare_service_loop();
			pcbios_int_16h_00h_thread(NULL);
			cleanup_service_loop();
			REQUEST_HARDWRE_UPDATE();
		}
	} else CPU_AX = key;
}

inline void pcbios_int_16h_01h()
{
	UINT16 key;
	bool ret;
	do {
		ret = pcbios_update_key_code(false, false, &key);
		if(!ret) break;
		if(((key & 0xff) == 0xe0) && ((CPU_AX >> 8) == 1)) {
			key &= 0xff00;
		}
	} while(!ret);
	if(ret) {
		CPU_AX = key;
		CPU_SET_Z_FLAG(0);
	} else {
		CPU_SET_Z_FLAG(1);
	}
}

inline void pcbios_int_16h_02h()
{
/*	CPU_AL  = KeyLocked (VK_INSERT ) ? 0x80 : 0;
	CPU_AL |= KeyLocked (VK_CAPITAL) ? 0x40 : 0;
	CPU_AL |= KeyLocked (VK_NUMLOCK) ? 0x20 : 0;
	CPU_AL |= KeyLocked (VK_SCROLL ) ? 0x10 : 0;
	CPU_AL |= KeyPressed(VK_MENU   ) ? 0x08 : 0;
	CPU_AL |= KeyPressed(VK_CONTROL) ? 0x04 : 0;
	CPU_AL |= KeyPressed(VK_LSHIFT ) ? 0x02 : 0;
	CPU_AL |= KeyPressed(VK_RSHIFT ) ? 0x01 : 0;*/
	CPU_AL = mem[0x417];
}

inline void pcbios_int_16h_03h()
{
	static UINT16 status = 0;
	
	switch(CPU_AL) {
	case 0x05:
		status = CPU_BX;
		break;
	case 0x06:
		CPU_BX = status;
		break;
	default:
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_16h_05h()
{
	if(pcbios_set_key_buffer(CPU_CL, CPU_CH)) {
		CPU_AL = 0x00;
	} else {
		CPU_AL = 0x01;
	}
}

inline void pcbios_int_16h_09h()
{
	CPU_AL  = 0x00;
//	CPU_AL |= 0x01;	// INT 16/AX=0300h supported	(set default delay and rate (PCjr and some PS/2))
//	CPU_AL |= 0x02;	// INT 16/AX=0304h supported	(turn off typematic repeat (PCjr and some PS/2))
	CPU_AL |= 0x04;	// INT 16/AX=0305h supported	(set repeat rate and delay (AT,PS))
	CPU_AL |= 0x08;	// INT 16/AX=0306h supported	(get current typematic rate and delay (newer PS/2s))
	CPU_AL |= 0x10;	// INT 16/AH=0Ah supported	(get keyboard id)
	CPU_AL |= 0x20;	// INT 16/AH=10h-12h supported	(enhanced keyboard support)
//	CPU_AL |= 0x40;	// INT 16/AH=20h-22h supported	(122-key keyboard support)
//	CPU_AL |= 0x80;	// reserved
}

inline void pcbios_int_16h_0ah()
{
//	CPU_BX = 0x41ab;	// MF2 Keyboard (usually in translate mode)
	CPU_BX = 0x83ab;	// MF2 Keyboard (pass-through mode)
}

inline void pcbios_int_16h_12h()
{
	pcbios_int_16h_02h();
	
	/*CPU_AH  = 0;//KeyPressed(VK_SYSREQ  ) ? 0x80 : 0;
	CPU_AH |= KeyPressed(VK_CAPITAL ) ? 0x40 : 0;
	CPU_AH |= KeyPressed(VK_NUMLOCK ) ? 0x20 : 0;
	CPU_AH |= KeyPressed(VK_SCROLL  ) ? 0x10 : 0;
	CPU_AH |= KeyPressed(VK_RMENU   ) ? 0x08 : 0;
	CPU_AH |= KeyPressed(VK_RCONTROL) ? 0x04 : 0;
	CPU_AH |= KeyPressed(VK_LMENU   ) ? 0x02 : 0;
	CPU_AH |= KeyPressed(VK_LCONTROL) ? 0x01 : 0;*/
	CPU_AH = (mem[0x418] & 0x73) | (mem[0x496] & 0x0c);
}

inline void pcbios_int_16h_13h()
{
	// NOTE: Standard IME on Windows10 is buggy and IME_CMODE_ROMAN bit of ConversionMode is not correct
	switch(CPU_AL) {
	case 0x00:
		if(CPU_DL & 0x81) {
			set_ime_open_status(TRUE);
#if 0
			DWORD dwConv = 0x0000;
			if(CPU_DL & 0x01) {
				dwConv |= IME_CMODE_FULLSHAPE;
			}
			if((CPU_DL & 0x06) == 0x02) {
				dwConv |= IME_CMODE_NATIVE | IME_CMODE_KATAKANA;
			} else if((CPU_DL & 0x06) == 0x04) {
				dwConv |= IME_CMODE_NATIVE;
			}
			if(CPU_DL & 0x40) {
				dwConv |= IME_CMODE_ROMAN;
			}
			set_ime_conversion_mode(dwConv);
#endif
		} else {
			set_ime_open_status(FALSE);
		}
		break;
	case 0x01:
		CPU_DL = 0x00;
		if(get_ime_open_status()) {
#if 0
			DWORD dwConv = get_ime_conversion_mode();
			if(dwConv & IME_CMODE_FULLSHAPE) {
				CPU_DL |= 0x01; // full-size rather than half-size
			}
			if(dwConv & IME_CMODE_NATIVE) {
				if(dwConv & IME_CMODE_KATAKANA) {
					CPU_DL |= 0x02; // Katakana
				} else {
					CPU_DL |= 0x04; // Hiragana
				}
			}
			if(dwConv & IME_CMODE_ROMAN) {
				CPU_DX |= 0x40; // Romaji enabled
			}
			CPU_DL |= 0x80; // Katakana to Kanji conversion enabled
#else
			CPU_DL = 0x81;
#endif
		}
		break;
	default:
		unimplemented_16h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x16, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_16h_14h()
{
	static UINT8 status = 0;
	
	switch(CPU_AL) {
	case 0x00:
	case 0x01:
		status = CPU_AL;
		break;
	case 0x02:
		CPU_AL = status;
		break;
	default:
		unimplemented_16h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x16, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_16h_50h()
{
	static int mode = -1;
	
	if(mode == -1) {
		if(get_input_code_page() == 932) {
			mode = 81;
		} else {
			mode = 1;
		}
	}
	switch(CPU_AL) {
	case 0x00:
		if(CPU_BX == 1 || CPU_BX == 81) {
			mode = CPU_BX;
			CPU_AL = 0x00;
		} else {
			CPU_AL = 0x01;
		}
		break;
	case 0x01:
		CPU_BX = mode;
		CPU_AL = 0x00;
	default:
		unimplemented_16h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x16, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_16h_51h()
{
	// http://radioc.web.fc2.com/column/ax/kb_bios.htm
	pcbios_int_16h_02h();
	
	// NOTE: toggle status of VK_KANA seems to be incorrect on Windows10
	CPU_AH = KeyLocked(VK_KANA) ? 0x02 : 0;
}

inline void pcbios_int_16h_55h()
{
	switch(CPU_AL) {
	case 0x00:
		// keyboard tsr is not present
		break;
	case 0xfe:
		// handlers for INT 08, INT 09, INT 16, INT 1B, and INT 1C are installed
		break;
	case 0xff:
		break;
	default:
		unimplemented_16h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x16, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_16h_6fh()
{
	switch(CPU_AL) {
	case 0x00:
		// HP Vectra EX-BIOS - "F16_INQUIRE" - Extended BIOS is not installed
		break;
	default:
		unimplemented_16h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x16, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void pcbios_int_16h_f0h()
{
	DWORD freq = 0;
	if(pit[2].mode == 3 && !pit[2].low_write && !pit[2].high_write) {
		freq = (DWORD)((double)PIT_FREQ / PIT_COUNT_VALUE(2) + 0.5);
	}
	if(freq < 37 || freq > 32767) {
		freq = 904;
	}
	Beep(freq, (DWORD)(54.9254 * CPU_BL + 0.5));
}

inline void pcbios_int_16h_f1h()
{
	// NOTE: toggle status of VK_KANA seems to be incorrect on Windows10
	UINT8 kana = KeyLocked(VK_KANA   ) ? 0x10 : 0;
	UINT8 num  = KeyLocked(VK_NUMLOCK) ? 0x20 : 0;
	UINT8 caps = KeyLocked(VK_CAPITAL) ? 0x40 : 0;
	
	if((CPU_AL & 0x10) != kana) {
		// Hitting KANA key will make IME opened, so it needs to be closed
		BOOL bImeOn = get_ime_open_status();
		hit_key(VK_KANA);
		if(!bImeOn) {
			Sleep(10);
			set_ime_open_status(FALSE);
		}
	}
	if((CPU_AL & 0x20) != num) {
		hit_key(VK_NUMLOCK);
	}
	if((CPU_AL & 0x40) != caps) {
		hit_key(VK_CAPITAL);
	}
}

inline void pcbios_int_16h_f5h()
{
	if(!pcbios_set_key_buffer(CPU_BL, CPU_BH)) {
		CPU_AX = pcbios_get_key_buffer_count();
	} else {
		CPU_AX = 0xffff;
	}
}

inline void pcbios_int_16h_f6h()
{
	if(!pcbios_is_key_buffer_full()) {
		CPU_AX = pcbios_get_key_buffer_count();
	} else {
		CPU_AX = 0xffff;
	}
//	CPU_BX = 0x3130; // J-3100
}

UINT16 pcbios_printer_jis2sjis(UINT16 jis)
{
	UINT8 hi = jis >> 8;
	UINT8 lo = jis & 0xff;
	
	lo = (hi & 0x01) ? lo - 0x1f : lo + 0x7d;
	hi = (hi - 0x21) / 2 + 0x81;
	hi = (hi >= 0xa0) ? hi + 0x40 : hi;
	lo = (lo >= 0x7f) ? lo + 0x01 : lo;
	
	return((hi << 8) + lo);
}

UINT16 pcbios_printer_sjis2jis(UINT16 sjis)
{
	UINT8 hi = sjis >> 8;
	UINT8 lo = sjis & 0xff;
	
	if(hi == 0x80 || (hi >= 0xeb && hi <= 0xef) || (hi >= 0xf4 && hi <= 0xff)) {
		return(0x2121);
	}
	if((lo >= 0x00 && lo <= 0x3f) || lo == 0x7f || (lo >= 0xfd && lo <= 0xff)) {
		return(0x2121);
	}
	if(hi >= 0xf0 && hi <= 0xf3) {
		// gaiji
		if(lo >= 0x40 && lo <= 0x7e) {
			return(0x7721 + lo - 0x40 + (hi - 0xf0) * 0x200);
		}
		if(lo >= 0x80 && lo <= 0x9e) {
			return(0x7760 + lo - 0x80 + (hi - 0xf0) * 0x200);
		}
		if(lo >= 0x9f && lo <= 0xfc) {
			return(0x7821 + lo - 0x9f + (hi - 0xf0) * 0x200);
		}
	}
	hi = (hi >= 0xe0) ? hi - 0x40 : hi;
	lo = (lo >= 0x80) ? lo - 0x01 : lo;
	hi = ((lo >= 0x9e) ? 1 : 0) + (hi - 0x81) * 2 + 0x21;
	lo = ((lo >= 0x9e) ? lo - 0x9e : lo - 0x40) + 0x21;
	
	return((hi << 8) + lo);
}

// AXƒeƒNƒjƒJƒ‹ƒŠƒtƒ@ƒŒƒ“ƒXƒKƒCƒh 1989
// •t˜^10 “ú–{ŒêŠg’£PRINTER DRIVER NIOSŠTŽd—l
// 6. ƒRƒ“ƒgƒ[ƒ‹ƒR[ƒh‚Ì‰ðÍ

void pcbios_printer_out(int c, UINT8 data)
{
	// NOTE: this function considers only ESC/P compatible control code
	if(pio[c].conv_mode) {
#ifdef SUPPORT_PRINT_PR201
		// minimum implementation for PC-PR201 compatible control code
		if(c == 0 && printer_type == PRINTER_PCPR201) {
		if(pio[c].sjis_hi != 0) {
			if(!pio[c].jis_mode) {
					printer_out(c, 0x1b);
					printer_out(c, 0x4b);
					pio[c].jis_mode = true;
				}
				UINT16 jis = pcbios_printer_sjis2jis((pio[c].sjis_hi << 8) | data);
				printer_out(c, jis >> 8);
				printer_out(c, jis & 0xff);
				pio[c].sjis_hi = 0;
			} else if((data >= 0x80 && data <= 0x9f) || (data >= 0xe0 && data <= 0xff)) {
				pio[c].sjis_hi = data;
			} else {
				if(pio[c].jis_mode) {
					printer_out(c, 0x1b);
					printer_out(c, 0x48);
					pio[c].jis_mode = false;
				}
				printer_out(c, data);
			}
			return;
		}
#endif
		if(pio[c].sjis_hi != 0) {
			if(!pio[c].jis_mode) {
				printer_out(c, 0x1c);
				printer_out(c, 0x26);
				pio[c].jis_mode = true;
			}
			UINT16 jis = pcbios_printer_sjis2jis((pio[c].sjis_hi << 8) | data);
			printer_out(c, jis >> 8);
			printer_out(c, jis & 0xff);
			pio[c].sjis_hi = 0;
		} else if(pio[c].esc_buf[0] == 0x1b) {
			printer_out(c, data);
			if(pio[c].esc_len < sizeof(pio[c].esc_buf)) {
				pio[c].esc_buf[pio[c].esc_len] = data;
			}
			pio[c].esc_len++;
			
			switch(pio[c].esc_buf[1]) {
			case 0x33: // 1Bh 33h XX
			case 0x4a: // 1Bh 4Ah XX
			case 0x4e: // 1Bh 4Eh XX
			case 0x51: // 1Bh 51h XX
			case 0x55: // 1Bh 55h XX
			case 0x6c: // 1Bh 6Ch XX
			case 0x71: // 1Bh 71h XX
			case 0x72: // 1Bh 72h XX
				if(pio[c].esc_len == 3) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			case 0x24: // 1Bh 24h XX XX
			case 0x5c: // 1Bh 5Ch XX XX
				if(pio[c].esc_len == 4) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			case 0x2a: // 1Bh 2Ah XX XX XX data
				if(pio[c].esc_len >= 3) {
					switch(pio[c].esc_buf[2]) {
					case 0: case 1: case 2: case 3: case 4: case 6:
						if(pio[c].esc_len >= 5 && pio[c].esc_len == 5 + (pio[c].esc_buf[3] + pio[c].esc_buf[4] * 256) * 1) {
							pio[c].esc_buf[0] = 0x00;
						}
						break;
					case 32: case 33: case 38: case 39: case 40:
						if(pio[c].esc_len >= 5 && pio[c].esc_len == 5 + (pio[c].esc_buf[3] + pio[c].esc_buf[4] * 256) * 3) {
							pio[c].esc_buf[0] = 0x00;
						}
						break;
					case 71: case 72: case 73:
						if(pio[c].esc_len >= 5 && pio[c].esc_len == 5 + (pio[c].esc_buf[3] + pio[c].esc_buf[4] * 256) * 6) {
							pio[c].esc_buf[0] = 0x00;
						}
						break;
					default:
						pio[c].esc_buf[0] = 0x00;
						break;
					}
				}
				break;
			case 0x40: // 1Bh 40h
				if(pio[c].jis_mode) {
					printer_out(c, 0x1c);
					printer_out(c, 0x2e);
					pio[c].jis_mode = false;
				}
				pio[c].esc_buf[0] = 0x00;
				break;
			case 0x42: // 1Bh 42h data 00h
			case 0x44: // 1Bh 44h data 00h
				if(pio[c].esc_len >= 3 && data == 0) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			case 0x43: // 1Bh 43h (00h) XX
				if(pio[c].esc_len >= 3 && data != 0) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			default: // 1Bh XX
				pio[c].esc_buf[0] = 0x00;
				break;
			}
		} else if(pio[c].esc_buf[0] == 0x1c) {
			printer_out(c, data);
			if(pio[c].esc_len < sizeof(pio[c].esc_buf)) {
				pio[c].esc_buf[pio[c].esc_len] = data;
			}
			pio[c].esc_len++;
			
			switch(pio[c].esc_buf[1]) {
			case 0x21: // 1Ch 21h XX
			case 0x2d: // 1Ch 2Dh XX
			case 0x57: // 1Ch 57h XX
			case 0x6b: // 1Ch 6Bh XX
			case 0x72: // 1Ch 72h XX
			case 0x78: // 1Ch 78h XX
				if(pio[c].esc_len == 3) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			case 0x26: // 1Ch 26h
				pio[c].jis_mode = true;
				pio[c].esc_buf[0] = 0x00;
				break;
			case 0x2e: // 1Ch 2Eh
				pio[c].jis_mode = false;
				pio[c].esc_buf[0] = 0x00;
				break;
			case 0x32: // 1Ch 32h XX XX data
				if(pio[c].esc_len == 76) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			case 0x44: // 1Bh 44h data 00h
				if(pio[c].esc_len == 6) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			case 0x53: // 1Ch 53h XX XX
			case 0x54: // 1Ch 54h XX XX
				if(pio[c].esc_len == 4) {
					pio[c].esc_buf[0] = 0x00;
				}
				break;
			default: // 1Ch XX
				pio[c].esc_buf[0] = 0x00;
				break;
			}
		} else if(data == 0x1b || data == 0x1c) {
			printer_out(c, data);
			pio[c].esc_buf[0] = data;
			pio[c].esc_len = 1;
		} else if((data >= 0x80 && data <= 0x9f) || (data >= 0xe0 && data <= 0xff)) {
			pio[c].sjis_hi = data;
		} else {
			if(pio[c].jis_mode) {
				printer_out(c, 0x1c);
				printer_out(c, 0x2e);
				pio[c].jis_mode = false;
			}
			printer_out(c, data);
		}
	} else {
		if(pio[c].jis_mode) {
			printer_out(c, 0x1c);
			printer_out(c, 0x2e);
			pio[c].jis_mode = false;
		}
		printer_out(c, data);
	}
}

inline void pcbios_int_17h_00h()
{
	if(CPU_DX < 3) {
		pcbios_printer_out(CPU_DX, CPU_AL);
		CPU_AH = 0xd0;
	}
}

inline void pcbios_int_17h_01h()
{
	if(CPU_DX < 3) {
		CPU_AH = 0xd0;
	}
}

inline void pcbios_int_17h_02h()
{
	if(CPU_DX < 3) {
		CPU_AH = 0xd0;
	}
}

inline void pcbios_int_17h_03h()
{
	switch(CPU_AL) {
	case 0x00:
		if(CPU_DX < 3) {
			if(pio[CPU_DX].jis_mode) {
				printer_out(CPU_DX, 0x1c);
				printer_out(CPU_DX, 0x2e);
				pio[CPU_DX].jis_mode = false;
			}
			for(UINT16 i = 0; i < CPU_CX; i++) {
				printer_out(CPU_DX, mem[CPU_ES_BASE + CPU_BX + i]);
			}
			CPU_CX = 0x0000;
			CPU_AH = 0xd0;
		}
		break;
	default:
		unimplemented_17h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x17, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	}
}

inline void pcbios_int_17h_50h()
{
	switch(CPU_AL) {
	case 0x00:
		if(CPU_DX < 3) {
			if(CPU_BX == 0x0001) {
				pio[CPU_DX].conv_mode = false;
				CPU_AL = 0x00;
			} else if(CPU_BX == 0x0051) {
				pio[CPU_DX].conv_mode = true;
				CPU_AL = 0x00;
			} else {
				CPU_AL = 0x01;
			}
		} else {
			CPU_AL = 0x02;
		}
		break;
	case 0x01:
		if(CPU_DX < 3) {
			if(pio[CPU_DX].conv_mode) {
				CPU_BX = 0x0051;
			} else {
				CPU_BX = 0x0001;
			}
			CPU_AL = 0x00;
		} else {
			CPU_AL = 0x02;
		}
		break;
	default:
		unimplemented_17h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x17, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	}
}

inline void pcbios_int_17h_51h()
{
	if(CPU_DH >= 0x21 && CPU_DH <= 0x7e && CPU_DL >= 0x21 && CPU_DL <= 0x7e) {
		CPU_DX = pcbios_printer_jis2sjis(CPU_DX);
	} else {
		CPU_DX = 0x0000;
	}
}

inline void pcbios_int_17h_52h()
{
	if(((CPU_DH >= 0x81 && CPU_DH <= 0x9f) || (CPU_DH >= 0xe0 && CPU_DH <= 0xfc)) && (CPU_DL >= 0x40 && CPU_DL <= 0xfc && CPU_DL != 0x7f)) {
		CPU_DX = pcbios_printer_sjis2jis(CPU_DX);
	} else {
		CPU_DX = 0x0000;
	}
}

inline void pcbios_int_17h_84h()
{
	if(CPU_DX < 3) {
		if(pio[CPU_DX].jis_mode) {
			printer_out(CPU_DX, 0x1c);
			printer_out(CPU_DX, 0x2e);
			pio[CPU_DX].jis_mode = false;
		}
		printer_out(CPU_DX, CPU_AL);
		CPU_AH = 0xd0;
	}
}

inline void pcbios_int_17h_85h()
{
	pio[0].conv_mode = (CPU_AL == 0x00);
}

inline void pcbios_int_1ah_00h()
{
	pcbios_update_daily_timer_counter();
	CPU_CX = *(UINT16 *)(mem + 0x46e);
	CPU_DX = *(UINT16 *)(mem + 0x46c);
	CPU_AL = mem[0x470];
	mem[0x470] = 0;
}

inline int to_bcd(int t)
{
	int u = (t % 100) / 10;
	return (u << 4) | (t % 10);
}

inline int from_bcd(int t)
{
	return (t >> 4) * 10 + (t & 0x0f);
}

inline void pcbios_int_1ah_02h()
{
	SYSTEMTIME time;
	
	MyGetLocalTime(&time);
	CPU_CH = to_bcd(time.wHour);
	CPU_CL = to_bcd(time.wMinute);
	CPU_DH = to_bcd(time.wSecond);
	CPU_DL = 0x00;
}

inline void pcbios_int_1ah_03h()
{
	SYSTEMTIME time;
	
	MyGetLocalTime(&time);
	time.wHour = from_bcd(CPU_CH);
	time.wMinute = from_bcd(CPU_CL);
	time.wSecond = from_bcd(CPU_DH);
	MySetLocalTime(&time);
}

inline void pcbios_int_1ah_04h()
{
	SYSTEMTIME time;
	
	MyGetLocalTime(&time);
	CPU_CH = to_bcd(time.wYear / 100);
	CPU_CL = to_bcd(time.wYear % 100);
	CPU_DH = to_bcd(time.wMonth);
	CPU_DL = to_bcd(time.wDay);
}

inline void pcbios_int_1ah_05h()
{
	SYSTEMTIME time;
	
	MyGetLocalTime(&time);
	time.wYear = from_bcd(CPU_CH) * 100 + from_bcd(CPU_CL);
	time.wMonth = from_bcd(CPU_DH);
	time.wDay = from_bcd(CPU_DL);
	MySetLocalTime(&time);
}

inline void pcbios_int_1ah_0ah()
{
	SYSTEMTIME time;
	FILETIME file_time;
	WORD dos_date, dos_time;
	
	MyGetLocalTime(&time);
	SystemTimeToFileTime(&time, &file_time);
	FileTimeToDosDateTime(&file_time, &dos_date, &dos_time);
	CPU_CX = dos_date;
}

// msdos system call

inline void msdos_int_21h_56h(int lfn);

inline void msdos_int_21h_00h()
{
	msdos_process_terminate(CPU_CS, retval, 1);
}

DWORD WINAPI msdos_int_21h_01h_thread(LPVOID)
{
	CPU_AX_in_service &= 0xff00;
	CPU_AX_in_service |= msdos_getche(0x21, 0x01);
	
	if(ctrl_break_pressed) {
		ctrl_break_detected = true;
		ctrl_break_pressed = false;
	}
	if(ctrl_c_pressed) {
		ctrl_c_detected = true;
		ctrl_c_pressed = false;
	}
	service_exit = true;
	return(0);
}

inline void msdos_int_21h_01h()
{
	if(use_service_thread && !in_service && !in_service_29h &&
	   *(UINT16 *)(mem + 4 * 0x29 + 0) == (IRET_SIZE + 5 * 0x29) &&
	   *(UINT16 *)(mem + 4 * 0x29 + 2) == (IRET_TOP >> 4)) {
		// msdos_putch() will be used in this service
		// if int 29h is hooked, run this service in main thread to call int 29h
		start_service_loop(msdos_int_21h_01h_thread);
	} else {
		prepare_service_loop();
		msdos_int_21h_01h_thread(NULL);
		cleanup_service_loop();
		REQUEST_HARDWRE_UPDATE();
	}
}

inline void msdos_int_21h_02h()
{
	UINT8 data = CPU_DL;
	msdos_putch(data, 0x21, 0x02);
	CPU_AL = data;
	
	msdos_check_ctrl_break();
}

inline void msdos_int_21h_03h()
{
	CPU_AL = msdos_aux_in();
	
	msdos_check_ctrl_break();
}

inline void msdos_int_21h_04h()
{
	msdos_aux_out(CPU_DL);
	
	msdos_check_ctrl_break();
}

inline void msdos_int_21h_05h()
{
	msdos_prn_out(CPU_DL);
	
	msdos_check_ctrl_break();
}

inline void msdos_int_21h_06h()
{
	if(CPU_DL == 0xff) {
		if(msdos_kbhit()) {
			CPU_AL = msdos_getch(0x21, 0x06);
			CPU_SET_Z_FLAG(0);
		} else {
			CPU_AL = 0;
			CPU_SET_Z_FLAG(1);
			maybe_idle();
		}
	} else {
		UINT8 data = CPU_DL;
		msdos_putch(data, 0x21, 0x06);
		CPU_AL = data;
	}
}

DWORD WINAPI msdos_int_21h_07h_thread(LPVOID)
{
	CPU_AX_in_service &= 0xff00;
	CPU_AX_in_service |= msdos_getch(0x21, 0x07);
	
	service_exit = true;
	return(0);
}

inline void msdos_int_21h_07h()
{
	if(use_service_thread && !in_service && !in_service_29h) {
		start_service_loop(msdos_int_21h_07h_thread);
	} else {
		prepare_service_loop();
		msdos_int_21h_07h_thread(NULL);
		cleanup_service_loop();
		REQUEST_HARDWRE_UPDATE();
	}
}

DWORD WINAPI msdos_int_21h_08h_thread(LPVOID)
{
	CPU_AX_in_service &= 0xff00;
	CPU_AX_in_service |= msdos_getch(0x21, 0x08);
	
	if(ctrl_break_pressed) {
		ctrl_break_detected = true;
		ctrl_break_pressed = false;
	}
	if(ctrl_c_pressed) {
		ctrl_c_detected = true;
		ctrl_c_pressed = false;
	}
	service_exit = true;
	return(0);
}

inline void msdos_int_21h_08h()
{
	if(use_service_thread && !in_service && !in_service_29h) {
		start_service_loop(msdos_int_21h_08h_thread);
	} else {
		prepare_service_loop();
		msdos_int_21h_08h_thread(NULL);
		cleanup_service_loop();
		REQUEST_HARDWRE_UPDATE();
	}
}

inline void msdos_int_21h_09h()
{
	msdos_stdio_reopen();
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(1, current_psp);
	
	char *str = (char *)(mem + CPU_DS_BASE + CPU_DX);
	int len = 0;
	
	while(str[len] != '$' && len < 0x10000) {
		len++;
	}
	if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
		// stdout is redirected to file
		msdos_write(fd, str, len);
	} else {
		for(int i = 0; i < len; i++) {
			msdos_putch(str[i], 0x21, 0x09);
		}
	}
	CPU_AL = '$';
	
	msdos_check_ctrl_break();
}

DWORD WINAPI msdos_int_21h_0ah_thread(LPVOID)
{
	int ofs = CPU_DS_BASE_in_service + CPU_DX_in_service;
	int max = mem[ofs] - 1;
	UINT8 *buf = mem + ofs + 2;
	int p = 0;
	
	while(1) {
		int chr = msdos_getch(0x21, 0x0a);
		
		if(ctrl_break_pressed || ctrl_c_pressed) {
			p = 0;
			process_t *process = msdos_process_info_get(current_psp);
			int fd = msdos_psp_get_file_table(1, current_psp);
			if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
				// output 03h (ETX) when stdout is redirected to file
				msdos_putch(0x03, 0x21, 0x0a);
			} else {
				// output ^C
				msdos_putch(0x5e, 0x21, 0x0a);
				msdos_putch(0x43, 0x21, 0x0a);
				pcbios_clear_key_buffer();
			}
			msdos_putch(0x0d, 0x21, 0x0a);
			msdos_putch(0x0a, 0x21, 0x0a);
			break;
		} else if(chr == 0x00) {
			// skip 2nd byte
			while((chr = msdos_getch(0x21, 0x0a)) == 0x00) {
			}
		} else if(chr == 0x08) {
			// back space
			if(p > 0) {
				p--;
				if(msdos_ctrl_code_check(buf[p], 0x21, 0x0a)) {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				} else if(p > 0 && msdos_kanji_2nd_byte_check(buf, p)) {
					p--;
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				} else {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				}
			}
		} else if(chr == 0x0d) {
			// carriage return
			break;
		} else if(chr == 0x1b) {
			// escape
			while(p > 0) {
				p--;
				if(msdos_ctrl_code_check(buf[p], 0x21, 0x0a)) {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				} else {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				}
			}
		} else if(p < max) {
			buf[p++] = chr;
			msdos_putch(chr, 0x21, 0x0a);
		}
	}
	buf[p] = 0x0d;
	msdos_putch(0x0d, 0x21, 0x0a);
	mem[ofs + 1] = p;
	
	if(ctrl_break_pressed) {
		ctrl_break_detected = true;
		ctrl_break_pressed = false;
	}
	if(ctrl_c_pressed) {
		ctrl_c_detected = true;
		ctrl_c_pressed = false;
	}
	service_exit = true;
	return(0);
}

inline void msdos_int_21h_0ah()
{
	if(mem[CPU_DS_BASE + CPU_DX] != 0x00) {
		if(use_service_thread && !in_service && !in_service_29h &&
		   *(UINT16 *)(mem + 4 * 0x29 + 0) == (IRET_SIZE + 5 * 0x29) &&
		   *(UINT16 *)(mem + 4 * 0x29 + 2) == (IRET_TOP >> 4)) {
			// msdos_putch() will be used in this service
			// if int 29h is hooked, run this service in main thread to call int 29h
			start_service_loop(msdos_int_21h_0ah_thread);
		} else {
			prepare_service_loop();
			msdos_int_21h_0ah_thread(NULL);
			cleanup_service_loop();
			REQUEST_HARDWRE_UPDATE();
		}
	}
}

inline void msdos_int_21h_0bh()
{
	if(msdos_kbhit()) {
		msdos_check_ctrl_break();
		CPU_AL = 0xff;
	} else {
		CPU_AL = 0x00;
		maybe_idle();
	}
}

inline void msdos_int_21h_0ch()
{
	// clear key buffer
	msdos_stdio_reopen();
	
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(0, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
		// stdin is redirected to file
	} else {
		while(msdos_kbhit()) {
			msdos_getch(0x21, 0x0c);
		}
	}
	
	switch(CPU_AL) {
	case 0x01:
		msdos_int_21h_01h();
		break;
	case 0x06:
		msdos_int_21h_06h();
		break;
	case 0x07:
		msdos_int_21h_07h();
		break;
	case 0x08:
		msdos_int_21h_08h();
		break;
	case 0x0a:
		msdos_int_21h_0ah();
		break;
	default:
		// the buffer is flushed but no input is attempted
		break;
	}
}

inline void msdos_int_21h_0dh()
{
}

inline void msdos_int_21h_0eh()
{
	if(CPU_DL < 26 && _chdrive(CPU_DL + 1) == 0) {
		msdos_cds_update(CPU_DL);
		msdos_sda_update(current_psp);
	}
	CPU_AL = 26; // zdrive
}

inline void msdos_int_21h_0fh()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	const char *path = msdos_fcb_path(fcb);
	HANDLE hFile = MyCreateFileA(path, GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	
	if(hFile == INVALID_HANDLE_VALUE) {
		CPU_AL = 0xff;
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(GetLastError());
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	} else {
		CPU_AL = 0;
		fcb->current_block = 0;
		fcb->record_size = 128;
		fcb->file_size = GetFileSize(hFile, NULL);
		fcb->handle = hFile;
	}
}

inline void msdos_int_21h_10h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	
	if(!CloseHandle(fcb->handle)) {
		CPU_AL = 0xff;
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(GetLastError());
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	} else {
		CPU_AL = 0;
	}
}

inline void msdos_int_21h_11h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(mem + CPU_DS_BASE + CPU_DX + (ext_fcb->flag == 0xff ? 7 : 0));
	
	process_t *process = msdos_process_info_get(current_psp);
	UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
	ext_fcb_t *ext_find = (ext_fcb_t *)(mem + dta_laddr);
	find_fcb_t *find = (find_fcb_t *)(mem + dta_laddr + (ext_fcb->flag == 0xff ? 7 : 0));
	const char *path = msdos_fcb_path(fcb);
	WIN32_FIND_DATAA fd = {0};
	
	dtainfo_t *dtainfo = msdos_dta_info_get(current_psp, dta_laddr);
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		FindClose(dtainfo->find_handle);
		dtainfo->find_handle = INVALID_HANDLE_VALUE;
	}
	my_strcpy_s(process->volume_label, sizeof(process->volume_label), msdos_volume_label(path));
	dtainfo->allowable_mask = (ext_fcb->flag == 0xff) ? ext_fcb->attribute : 0x20;
	bool label_only = (dtainfo->allowable_mask == 8);
	
	if((dtainfo->allowable_mask & 8) && !msdos_match_volume_label(path, msdos_short_volume_label(process->volume_label))) {
		dtainfo->allowable_mask &= ~8;
	}
	if(!label_only && (dtainfo->find_handle = MyFindFirstFileA(path, &fd)) != INVALID_HANDLE_VALUE) {
		while(!msdos_find_file_check_attribute(fd.dwFileAttributes, dtainfo->allowable_mask, 0) ||
		      !msdos_find_file_has_8dot3name(&fd)) {
			if(!MyFindNextFileA(dtainfo->find_handle, &fd)) {
				FindClose(dtainfo->find_handle);
				dtainfo->find_handle = INVALID_HANDLE_VALUE;
				break;
			}
		}
	}
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		if(ext_fcb->flag == 0xff) {
			ext_find->flag = 0xff;
			memset(ext_find->reserved, 0, 5);
			ext_find->attribute = (UINT8)(fd.dwFileAttributes & 0x3f);
		}
		find->drive = _getdrive();
		msdos_set_fcb_path((fcb_t *)find, msdos_short_name(&fd));
		find->attribute = (UINT8)(fd.dwFileAttributes & 0x3f);
		find->nt_res = 0;
		msdos_find_file_conv_local_time(&fd);
		find->create_time_ms = 0;
		FileTimeToDosDateTime(&fd.ftCreationTime, &find->creation_date, &find->creation_time);
		FileTimeToDosDateTime(&fd.ftLastAccessTime, &find->last_access_date, &find->last_write_time);
		FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->last_write_date, &find->last_write_time);
		find->cluster_hi = find->cluster_lo = 0;
		find->file_size = fd.nFileSizeLow;
		CPU_AL = 0x00;
	} else if(dtainfo->allowable_mask & 8) {
		if(ext_fcb->flag == 0xff) {
			ext_find->flag = 0xff;
			memset(ext_find->reserved, 0, 5);
			ext_find->attribute = 8;
		}
		find->drive = _getdrive();
		msdos_set_fcb_path((fcb_t *)find, msdos_short_volume_label(process->volume_label));
		find->attribute = 8;
		find->nt_res = 0;
		msdos_find_file_conv_local_time(&fd);
		find->create_time_ms = 0;
		FileTimeToDosDateTime(&fd.ftCreationTime, &find->creation_date, &find->creation_time);
		FileTimeToDosDateTime(&fd.ftLastAccessTime, &find->last_access_date, &find->last_write_time);
		FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->last_write_date, &find->last_write_time);
		find->cluster_hi = find->cluster_lo = 0;
		find->file_size = 0;
		dtainfo->allowable_mask &= ~8;
		CPU_AL = 0x00;
	} else {
		CPU_AL = 0xff;
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(GetLastError());
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	}
}

inline void msdos_int_21h_12h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
//	fcb_t *fcb = (fcb_t *)(mem + CPU_DS_BASE + CPU_DX + (ext_fcb->flag == 0xff ? 7 : 0));
	
	process_t *process = msdos_process_info_get(current_psp);
	UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
	ext_fcb_t *ext_find = (ext_fcb_t *)(mem + dta_laddr);
	find_fcb_t *find = (find_fcb_t *)(mem + dta_laddr + (ext_fcb->flag == 0xff ? 7 : 0));
	WIN32_FIND_DATAA fd = {0};
	
	dtainfo_t *dtainfo = msdos_dta_info_get(current_psp, dta_laddr);
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		if(MyFindNextFileA(dtainfo->find_handle, &fd)) {
			while(!msdos_find_file_check_attribute(fd.dwFileAttributes, dtainfo->allowable_mask, 0) ||
			      !msdos_find_file_has_8dot3name(&fd)) {
				if(!MyFindNextFileA(dtainfo->find_handle, &fd)) {
					FindClose(dtainfo->find_handle);
					dtainfo->find_handle = INVALID_HANDLE_VALUE;
					break;
				}
			}
		} else {
			FindClose(dtainfo->find_handle);
			dtainfo->find_handle = INVALID_HANDLE_VALUE;
		}
	}
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		if(ext_fcb->flag == 0xff) {
			ext_find->flag = 0xff;
			memset(ext_find->reserved, 0, 5);
			ext_find->attribute = (UINT8)(fd.dwFileAttributes & 0x3f);
		}
		find->drive = _getdrive();
		msdos_set_fcb_path((fcb_t *)find, msdos_short_name(&fd));
		find->attribute = (UINT8)(fd.dwFileAttributes & 0x3f);
		find->nt_res = 0;
		msdos_find_file_conv_local_time(&fd);
		find->create_time_ms = 0;
		FileTimeToDosDateTime(&fd.ftCreationTime, &find->creation_date, &find->creation_time);
		FileTimeToDosDateTime(&fd.ftLastAccessTime, &find->last_access_date, &find->last_write_time);
		FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->last_write_date, &find->last_write_time);
		find->cluster_hi = find->cluster_lo = 0;
		find->file_size = fd.nFileSizeLow;
		CPU_AL = 0x00;
	} else if(dtainfo->allowable_mask & 8) {
		if(ext_fcb->flag == 0xff) {
			ext_find->flag = 0xff;
			memset(ext_find->reserved, 0, 5);
			ext_find->attribute = 8;
		}
		find->drive = _getdrive();
		msdos_set_fcb_path((fcb_t *)find, msdos_short_volume_label(process->volume_label));
		find->attribute = 8;
		find->nt_res = 0;
		msdos_find_file_conv_local_time(&fd);
		find->create_time_ms = 0;
		FileTimeToDosDateTime(&fd.ftCreationTime, &find->creation_date, &find->creation_time);
		FileTimeToDosDateTime(&fd.ftLastAccessTime, &find->last_access_date, &find->last_write_time);
		FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->last_write_date, &find->last_write_time);
		find->cluster_hi = find->cluster_lo = 0;
		find->file_size = 0;
		dtainfo->allowable_mask &= ~8;
		CPU_AL = 0x00;
	} else {
		CPU_AL = 0xff;
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(GetLastError());
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	}
}

inline void msdos_int_21h_13h()
{
	WIN32_FIND_DATAA fd = {0};
	HANDLE hFind;
	DWORD error = ERROR_FILE_NOT_FOUND;
	
	CPU_AL = 0xff;
	
	if((hFind = MyFindFirstFileA(msdos_fcb_path((fcb_t *)(mem + CPU_DS_BASE + CPU_DX)), &fd)) != INVALID_HANDLE_VALUE) {
		do {
			if(!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
				if(!my_remove(fd.cFileName)) {
					CPU_AL = 0x00;
				} else {
					error = _doserrno;
				}
			}
		} while(MyFindNextFileA(hFind, &fd) != 0);
		FindClose(hFind);
	} else {
		error = GetLastError();
	}
	if(CPU_AL == 0xff) {
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(error);
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	}
}

inline void msdos_int_21h_14h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	process_t *process = msdos_process_info_get(current_psp);
	UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
	DWORD num = 0;
	
	if(SetFilePointer(fcb->handle, fcb->record_size * (fcb->current_block * 128 + fcb->cur_record), NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
		CPU_AL = 1;
	} else {
		if(!ReadFile(fcb->handle, mem + dta_laddr, fcb->record_size, &num, NULL) || num == 0) {
			CPU_AL = 1;
		} else if(num == fcb->record_size) {
			if(++fcb->cur_record >= 128) {
				fcb->current_block += fcb->cur_record / 128;
				fcb->cur_record %= 128;
			}
			CPU_AL = 0;
		} else {
			memset(mem + dta_laddr + num, 0, fcb->record_size - num);
			CPU_AL = 3;
		}
	}
}

inline void msdos_int_21h_15h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	process_t *process = msdos_process_info_get(current_psp);
	UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
	DWORD num = 0;
	
	if(SetFilePointer(fcb->handle, fcb->record_size * (fcb->current_block * 128 + fcb->cur_record), NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
		CPU_AL = 1;
	} else {
		BOOL res = WriteFile(fcb->handle, mem + dta_laddr, fcb->record_size, &num, NULL);
		fcb->file_size = GetFileSize(fcb->handle, NULL);
		
		if(!res) {
			CPU_AL = 1;
		} else if(num != fcb->record_size) {
			CPU_AL = (num == 0) ? 1 : 2;
		} else {
			if(++fcb->cur_record >= 128) {
				fcb->current_block += fcb->cur_record / 128;
				fcb->cur_record %= 128;
			}
			CPU_AL = 0;
		}
	}
}

inline void msdos_int_21h_16h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	const char *path = msdos_fcb_path(fcb);
	HANDLE hFile = MyCreateFileA(path, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, CREATE_ALWAYS, ext_fcb->flag == 0xff ? ext_fcb->attribute : FILE_ATTRIBUTE_NORMAL, NULL);
	
	if(hFile == INVALID_HANDLE_VALUE) {
		CPU_AL = 0xff;
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(GetLastError());
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	} else {
		CPU_AL = 0;
		fcb->current_block = 0;
		fcb->record_size = 128;
		fcb->file_size = 0;
		fcb->handle = hFile;
	}
}

inline void msdos_int_21h_17h()
{
	ext_fcb_t *ext_fcb_src = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb_src = (fcb_t *)(ext_fcb_src + (ext_fcb_src->flag == 0xff ? 1 : 0));
	fcb_t *fcb_dst = (fcb_t *)(mem + CPU_DS_BASE + CPU_DX + 16 + (ext_fcb_src->flag == 0xff ? 7 : 0));
	
	WIN32_FIND_DATAA fd = {0};
	HANDLE hFind;
	DWORD error = ERROR_FILE_NOT_FOUND;
	
	CPU_AL = 0xff;
	
	if((hFind = MyFindFirstFileA(msdos_fcb_path(fcb_src), &fd)) != INVALID_HANDLE_VALUE) {
		do {
			if(!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
				char path[MAX_PATH], *ext = NULL;
				char new_name[MAX_PATH] = {0}, new_ext[MAX_PATH] = {0};
				
				my_strcpy_s(path, sizeof(path), fd.cFileName);
				
				if((ext = my_strrchr(path, '.')) != NULL) {
					*ext++ = '\0';
					for(int i = 0; i < strlen(ext); i++) {
						char c = (i < 3) ? fcb_dst->file_name[8 + i] : (fcb_dst->file_name[10] == '?') ? '?' : '\0';
						new_ext[i] = (c == '?') ? ext[i] : (c == ' ') ? '\0' : c;
					}
				}
				for(int i = 0; i < strlen(path); i++) {
					char c = (i < 8) ? fcb_dst->file_name[i] : (fcb_dst->file_name[7] == '?') ? '?' : '\0';
					new_name[i] = (c == '?') ? path[i] : (c == ' ') ? '\0' : c;
				}
				if(new_ext[0] != '\0') {
					my_snprintf(path, sizeof(path), "%s.%s", new_name, new_ext);
				} else {
					my_strcpy_s(path, sizeof(path), new_name);
				}
				msdos_strupr(path);
				
				if(!my_rename(fd.cFileName, path)) {
					CPU_AL = 0x00;
				} else {
					error = _doserrno;
				}
			}
		} while(MyFindNextFileA(hFind, &fd) != 0);
		FindClose(hFind);
	} else {
		error = GetLastError();
	}
	if(CPU_AL == 0xff) {
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(error);
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	}
}

inline void msdos_int_21h_18h()
{
	CPU_AL = 0x00;
}

inline void msdos_int_21h_19h()
{
	CPU_AL = _getdrive() - 1;
}

inline void msdos_int_21h_1ah()
{
	process_t *process = msdos_process_info_get(current_psp);
	
	process->dta.w.l = CPU_DX;
	process->dta.w.h = CPU_DS;
	msdos_sda_update(current_psp);
}

inline void msdos_int_21h_1bh()
{
	int drive_num = _getdrive() - 1;
	UINT16 seg, ofs;
	
	if(msdos_drive_param_block_update(drive_num, &seg, &ofs, 1)) {
		dpb_t *dpb = (dpb_t *)(mem + (seg << 4) + ofs);
		CPU_AL = dpb->highest_sector_num + 1;
		CPU_CX = dpb->bytes_per_sector;
		CPU_DX = dpb->highest_cluster_num - 1;
		CPU_LOAD_SREG(CPU_DS_INDEX, seg);
		CPU_BX = ofs + offsetof(dpb_t, media_type);
	} else {
		CPU_AL = 0xff;
		CPU_SET_C_FLAG(1);
	}

}

inline void msdos_int_21h_1ch()
{
	int drive_num = (CPU_DL == 0) ? (_getdrive() - 1) : (CPU_DL - 1);
	UINT16 seg, ofs;
	
	if(msdos_drive_param_block_update(drive_num, &seg, &ofs, 1)) {
		dpb_t *dpb = (dpb_t *)(mem + (seg << 4) + ofs);
		CPU_AL = dpb->highest_sector_num + 1;
		CPU_CX = dpb->bytes_per_sector;
		CPU_DX = dpb->highest_cluster_num - 1;
		CPU_LOAD_SREG(CPU_DS_INDEX, seg);
		CPU_BX = ofs + offsetof(dpb_t, media_type);
	} else {
		CPU_AL = 0xff;
		CPU_SET_C_FLAG(1);
	}

}

inline void msdos_int_21h_1dh()
{
	CPU_AL = 0;
}

inline void msdos_int_21h_1eh()
{
	CPU_AL = 0;
}

inline void msdos_int_21h_1fh()
{
	int drive_num = _getdrive() - 1;
	UINT16 seg, ofs;
	
	if(msdos_drive_param_block_update(drive_num, &seg, &ofs, 1)) {
		CPU_AL = 0;
		CPU_LOAD_SREG(CPU_DS_INDEX, seg);
		CPU_BX = ofs;
	} else {
		CPU_AL = 0xff;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_20h()
{
	CPU_AL = 0;
}

inline void msdos_int_21h_21h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	UINT32 rec = (fcb->record_size >= 64) ? fcb->rand_record & 0xffffff : fcb->rand_record;
	
	fcb->current_block = rec / 128;
	fcb->cur_record = rec % 128;
	
	if(SetFilePointer(fcb->handle, fcb->record_size * rec, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
		CPU_AL = 1;
	} else {
		process_t *process = msdos_process_info_get(current_psp);
		UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
		memset(mem + dta_laddr, 0, fcb->record_size);
		DWORD num = 0;
		if(!ReadFile(fcb->handle, mem + dta_laddr, fcb->record_size, &num, NULL) || num == 0) {
			CPU_AL = 1;
		} else {
			CPU_AL = (num == fcb->record_size) ? 0 : 3;
		}
	}
}

inline void msdos_int_21h_22h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	UINT32 rec = (fcb->record_size >= 64) ? fcb->rand_record & 0xffffff : fcb->rand_record;
	
	fcb->current_block = rec / 128;
	fcb->cur_record = rec % 128;
	
	if(SetFilePointer(fcb->handle, fcb->record_size * rec, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
		CPU_AL = 1;
	} else {
		process_t *process = msdos_process_info_get(current_psp);
		UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
		DWORD num = 0;
		WriteFile(fcb->handle, mem + dta_laddr, fcb->record_size, &num, NULL);
		fcb->file_size = GetFileSize(fcb->handle, NULL);
		CPU_AL = (num == fcb->record_size) ? 0 : 1;
	}
}

inline void msdos_int_21h_23h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	const char *path = msdos_fcb_path(fcb);
	HANDLE hFile = MyCreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
	
	if(hFile == INVALID_HANDLE_VALUE) {
		CPU_AL = 0xff;
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = msdos_error_code(GetLastError());
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	} else {
		UINT32 size = GetFileSize(hFile, NULL);
		UINT32 rec = size / fcb->record_size + ((size % fcb->record_size) != 0);
		fcb->rand_record = (fcb->record_size >= 64) ? (fcb->rand_record & 0xff000000) | (rec & 0xffffff) : rec;
		CloseHandle(hFile);
		CPU_AL = 0;
	}
}

inline void msdos_int_21h_24h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	UINT32 rec = fcb->current_block * 128 + fcb->cur_record;
	
	fcb->rand_record = (fcb->record_size >= 64) ? (fcb->rand_record & 0xff000000) | (rec & 0xffffff) : rec;
}

inline void msdos_int_21h_25h()
{
	*(UINT16 *)(mem + 4 * CPU_AL + 0) = CPU_DX;
	*(UINT16 *)(mem + 4 * CPU_AL + 2) = CPU_DS;
}

inline void msdos_int_21h_26h()
{
	psp_t *psp = (psp_t *)(mem + (CPU_DX << 4));
	
	memcpy(mem + (CPU_DX << 4), mem + (current_psp << 4), sizeof(psp_t));
	psp->first_mcb = CPU_DX + (PSP_SIZE >> 4);
	psp->int_22h.dw = *(UINT32 *)(mem + 4 * 0x22);
	psp->int_23h.dw = *(UINT32 *)(mem + 4 * 0x23);
	psp->int_24h.dw = *(UINT32 *)(mem + 4 * 0x24);
	psp->parent_psp = 0;
	
	CPU_AL = 0xf0; // AL is destroyed
}

inline void msdos_int_21h_27h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	UINT32 rec = (fcb->record_size >= 64) ? fcb->rand_record & 0xffffff : fcb->rand_record;
	
	if(SetFilePointer(fcb->handle, fcb->record_size * rec, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
		CPU_AL = 1;
	} else if(CPU_CX == 0) {
		CPU_AL = 0;
	} else {
		process_t *process = msdos_process_info_get(current_psp);
		UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
		UINT32 len = fcb->record_size * CPU_CX;
		DWORD num = 0;
		if(!ReadFile(fcb->handle, mem + dta_laddr, len, &num, NULL) || num == 0) {
			CPU_AL = 1;
			CPU_CX = 0;
		} else {
			int leftover = num % fcb->record_size;
			UINT16 nrec = num / fcb->record_size + (leftover != 0);
			rec += nrec;
			fcb->rand_record = (fcb->record_size >= 64) ? (fcb->rand_record & 0xff000000) | (rec & 0xffffff) : rec;
			CPU_AL = !leftover ? ((num != len) ? 1 : 0) : 3;
			CPU_CX = nrec;
			if(leftover) {
				memset(mem + dta_laddr + num, 0, fcb->record_size - leftover);
			}
		}
	}
	fcb->current_block = rec / 128;
	fcb->cur_record = rec % 128;
}

inline void msdos_int_21h_28h()
{
	ext_fcb_t *ext_fcb = (ext_fcb_t *)(mem + CPU_DS_BASE + CPU_DX);
	fcb_t *fcb = (fcb_t *)(ext_fcb + (ext_fcb->flag == 0xff ? 1 : 0));
	if(!fcb->record_size) {
		fcb->record_size = 128;
	}
	UINT32 rec = (fcb->record_size >= 64) ? fcb->rand_record & 0xffffff : fcb->rand_record;
	
	if(SetFilePointer(fcb->handle, fcb->record_size * rec, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
		CPU_AL = 1;
	} else if(CPU_CX == 0) {
		if(!SetEndOfFile(fcb->handle)) {
			CPU_AL = 1;
		} else {
			fcb->file_size = GetFileSize(fcb->handle, NULL);
			CPU_AL = 0;
		}
	} else {
		process_t *process = msdos_process_info_get(current_psp);
		UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
		UINT32 len = fcb->record_size * CPU_CX;
		DWORD num = 0;
		WriteFile(fcb->handle, mem + dta_laddr, len, &num, NULL);
		fcb->file_size = GetFileSize(fcb->handle, NULL);
		UINT16 nrec = num / fcb->record_size + ((num % fcb->record_size) != 0);
		rec += nrec;
		fcb->rand_record = (fcb->record_size >= 64) ? (fcb->rand_record & 0xff000000) | (rec & 0xffffff) : rec;
		CPU_AL = (num == len) ? 0 : 1;
		CPU_CX = nrec;
	}
	fcb->current_block = rec / 128;
	fcb->cur_record = rec % 128;
}

inline void msdos_int_21h_29h()
{
	int ofs = 0;//CPU_DS_BASE + CPU_SI;
	char buffer[1024], name[MAX_PATH], ext[MAX_PATH];
	UINT8 drv = 0;
	char sep_chars[] = ":.;,=+";
	char end_chars[] = "\\<>|/\"[]";
	char spc_chars[] = " \t";
	
	memcpy(buffer, mem + CPU_DS_BASE + CPU_SI, 1023);
	buffer[1023] = 0;
	memset(name, 0x20, sizeof(name));
	memset(ext, 0x20, sizeof(ext));
	
	if(CPU_AL & 1) {
		ofs += (int)strspn((char *)(buffer + ofs), spc_chars);
		if(my_strchr(sep_chars, buffer[ofs]) && buffer[ofs] != '\0') {
			ofs++;
		}
	}
	ofs += (int)strspn((char *)(buffer + ofs), spc_chars);
	
	if(buffer[ofs + 1] == ':') {
		if(buffer[ofs] >= 'a' && buffer[ofs] <= 'z') {
			drv = buffer[ofs] - 'a' + 1;
			ofs += 2;
		} else if(buffer[ofs] >= 'A' && buffer[ofs] <= 'Z') {
			drv = buffer[ofs] - 'A' + 1;
			ofs += 2;
		}
	}
	for(int i = 0, is_lead_byte = 0; i < MAX_PATH; i++) {
		UINT8 c = buffer[ofs];
		if(is_lead_byte) {
			is_lead_byte = 0;
		} else if(msdos_lead_byte_check(c)) {
			is_lead_byte = 1;
		} else if(c <= 0x20 || my_strchr(end_chars, c) || my_strchr(sep_chars, c)) {
			break;
		} else if(c >= 'a' && c <= 'z') {
			c -= 0x20;
		}
		ofs++;
		name[i] = c;
	}
	if(buffer[ofs] == '.') {
		ofs++;
		for(int i = 0, is_lead_byte = 0; i < MAX_PATH; i++) {
			UINT8 c = buffer[ofs];
			if(is_lead_byte) {
				is_lead_byte = 0;
			} else if(msdos_lead_byte_check(c)) {
				is_lead_byte = 1;
			} else if(c <= 0x20 || my_strchr(end_chars, c) || my_strchr(sep_chars, c)) {
				break;
			} else if(c >= 'a' && c <= 'z') {
				c -= 0x20;
			}
			ofs++;
			ext[i] = c;
		}
	}
	int si = CPU_SI + ofs;
	int ds = CPU_DS;
	while(si > 0xffff) {
		si -= 0x10;
		ds++;
	}
	CPU_SI = si;
	CPU_LOAD_SREG(CPU_DS_INDEX, ds);
	
	UINT8 *fcb = mem + CPU_ES_BASE + CPU_DI;
	if(!(CPU_AL & 2) || drv != 0) {
		fcb[0] = drv;
	}
	if(!(CPU_AL & 4) || name[0] != 0x20) {
		memcpy(fcb + 1, name, 8);
	}
	if(!(CPU_AL & 8) || ext[0] != 0x20) {
		memcpy(fcb + 9, ext, 3);
	}
	for(int i = 1, found_star = 0; i < 1 + 8; i++) {
		if(fcb[i] == '*') {
			found_star = 1;
		}
		if(found_star) {
			fcb[i] = '?';
		}
	}
	for(int i = 9, found_star = 0; i < 9 + 3; i++) {
		if(fcb[i] == '*') {
			found_star = 1;
		}
		if(found_star) {
			fcb[i] = '?';
		}
	}
	
	if(drv == 0 || msdos_is_valid_drive(drv - 1)) {
		if(memchr(fcb + 1, '?', 8 + 3)) {
			CPU_AL = 0x01;
		} else {
			CPU_AL = 0x00;
		}
	} else {
		CPU_AL = 0xff;
		// set extended error
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		sda->int21h_5d0ah_called = 0;
		sda->extended_error_code = ERROR_INVALID_DRIVE;
		sda->error_class = msdos_error_class(sda->extended_error_code);
		sda->suggested_action = 6; // ignore
		sda->locus_of_last_error = 2; // block device
	}
}

inline void msdos_int_21h_2ah()
{
	SYSTEMTIME sTime;
	
	MyGetLocalTime(&sTime);
	CPU_CX = sTime.wYear;
	CPU_DH = (UINT8)sTime.wMonth;
	CPU_DL = (UINT8)sTime.wDay;
	CPU_AL = (UINT8)sTime.wDayOfWeek;
}

inline void msdos_int_21h_2bh()
{
	SYSTEMTIME sTime;
	
	MyGetLocalTime(&sTime);
	sTime.wYear = CPU_CX;
	sTime.wMonth = CPU_DH;
	sTime.wDay = CPU_DL;
	
	if(MySetLocalTime(&sTime)) {
		CPU_AL = 0x00;
	} else {
		CPU_AL = 0xff;
	}
}

inline void msdos_int_21h_2ch()
{
	SYSTEMTIME sTime;
	
	MyGetLocalTime(&sTime);
	CPU_CH = (UINT8)sTime.wHour;
	CPU_CL = (UINT8)sTime.wMinute;
	CPU_DH = (UINT8)sTime.wSecond;
	CPU_DL = (UINT8)(sTime.wMilliseconds / 10);
}

inline void msdos_int_21h_2dh()
{
	SYSTEMTIME sTime;
	
	MyGetLocalTime(&sTime);
	sTime.wHour = CPU_CH;
	sTime.wMinute = CPU_CL;
	sTime.wSecond = CPU_DH;
	sTime.wMilliseconds = CPU_DL * 10;
	
	if(MySetLocalTime(&sTime)) {
		CPU_AL = 0x00;
	} else {
		CPU_AL = 0xff;
	}
}

inline void msdos_int_21h_2eh()
{
	process_t *process = msdos_process_info_get(current_psp);
	
	process->verify = CPU_AL;
}

inline void msdos_int_21h_2fh()
{
	process_t *process = msdos_process_info_get(current_psp);
	
	CPU_BX = process->dta.w.l;
	CPU_LOAD_SREG(CPU_ES_INDEX, process->dta.w.h);
}

inline void msdos_int_21h_30h()
{
	// Version Flag / OEM
	if(CPU_AL == 0x01) {
#ifdef SUPPORT_HMA
		CPU_BX = 0x0000;
#else
		CPU_BX = 0x1000; // DOS is in HMA
#endif
	} else {
		// NOTE: EXDEB invites BL shows the machine type (0=PC-98, 1=PC/AT, 2=FMR),
		// but this is not correct on Windows 98 SE
//		CPU_BX = 0xff01;	// OEM = Microsoft, PC/AT
		CPU_BX = 0xff00;	// OEM = Microsoft
	}
	CPU_CX = 0x0000;
	CPU_AL = ((psp_t *)(mem + (current_psp << 4)))->dos_major_version;
	CPU_AH = ((psp_t *)(mem + (current_psp << 4)))->dos_minor_version;
}

inline void msdos_int_21h_31h()
{
	try {
		msdos_mem_realloc(current_psp, CPU_DX, NULL);
	} catch(...) {
		// recover the broken MCB
		msdos_mem_recover_mcb(current_psp - 1);
		msdos_mem_realloc(current_psp, CPU_DX, NULL);
	}
	msdos_process_terminate(current_psp, CPU_AL | 0x300, 0);
}

inline void msdos_int_21h_32h()
{
	int drive_num = (CPU_DL == 0) ? (_getdrive() - 1) : (CPU_DL - 1);
	UINT16 seg, ofs;
	
	if(msdos_drive_param_block_update(drive_num, &seg, &ofs, 1)) {
		CPU_AL = 0;
		CPU_LOAD_SREG(CPU_DS_INDEX, seg);
		CPU_BX = ofs;
	} else {
		CPU_AL = 0xff;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_33h()
{
	char path[MAX_PATH];
	char drive = 3; // C:
	
	switch(CPU_AL) {
	case 0x00:
		CPU_DL = ctrl_break_checking;
		break;
	case 0x01:
		ctrl_break_checking = CPU_DL;
		break;
	case 0x02:
		{
			UINT8 old = ctrl_break_checking;
			ctrl_break_checking = CPU_DL;
			CPU_DL = old;
		}
		break;
	case 0x03:
	case 0x04:
		// DOS 4.0+ - Unused
		break;
	case 0x05:
		if(GetSystemDirectoryA(path, MAX_PATH) != 0) {
			if(path[0] >= 'a' && path[0] <= 'z') {
				drive = path[0] - 'a' + 1;
			} else if(path[0] >= 'A' && path[0] <= 'Z') {
				drive = path[0] - 'A' + 1;
			}
		}
		CPU_DL = (UINT8)drive;
		break;
	case 0x06:
		// True MS-DOS version
		CPU_BL = true_major_version;
		CPU_BH = true_minor_version;
		CPU_DL = 0;
#ifdef SUPPORT_HMA
		CPU_DH = 0x00;
#else
		CPU_DH = 0x10; // DOS is in HMA
#endif
		break;
	case 0x07:
		if(CPU_DL == 0) {
			((dos_info_t *)(mem + DOS_INFO_TOP))->dos_flag &= ~0x20;
		} else if(CPU_DL == 1) {
			((dos_info_t *)(mem + DOS_INFO_TOP))->dos_flag |= 0x20;
		}
		break;
	case 0xfa:
		// FreeDOS Extension
		CPU_AL = cpu_type;
		break;
	case 0xfc:
		// FreeDOS Extension
		((psp_t *)(mem + (current_psp << 4)))->dos_major_version = CPU_BL;
		((psp_t *)(mem + (current_psp << 4)))->dos_minor_version = CPU_BH;
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
//		CPU_AX = 0x01;
//		CPU_SET_C_FLAG(1);
		CPU_AL = 0xff;
		break;
	}
}

inline void msdos_int_21h_34h()
{
	CPU_LOAD_SREG(CPU_ES_INDEX, SDA_TOP >> 4);
	CPU_BX = offsetof(sda_t, indos_flag);
}

inline void msdos_int_21h_35h()
{
	CPU_BX = *(UINT16 *)(mem + 4 * CPU_AL + 0);
	CPU_LOAD_SREG(CPU_ES_INDEX, *(UINT16 *)(mem + 4 * CPU_AL + 2));
}

inline void msdos_int_21h_36h()
{
	struct _diskfree_t df = {0};
	
	if(_getdiskfree(CPU_DL, &df) == 0) {
		CPU_AX = (UINT16)df.sectors_per_cluster;
		CPU_CX = (UINT16)df.bytes_per_sector;
		CPU_BX = df.avail_clusters > 0xFFFF ? 0xFFFF : (UINT16)df.avail_clusters;
		CPU_DX = df.total_clusters > 0xFFFF ? 0xFFFF : (UINT16)df.total_clusters;
	} else {
		CPU_AX = 0xffff;
	}
}

inline void msdos_int_21h_37h()
{
	static UINT8 dev_flag = 0xff;
	
	switch(CPU_AL) {
	case 0x00:
		{
			process_t *process = msdos_process_info_get(current_psp);
			CPU_AL = 0x00;
			CPU_DL = process->switchar;
		}
		break;
	case 0x01:
		{
			process_t *process = msdos_process_info_get(current_psp);
			CPU_AL = 0x00;
			process->switchar = CPU_DL;
			msdos_sda_update(current_psp);
		}
		break;
	case 0x02:
		CPU_AL = 0x00;
		CPU_DL = dev_flag;
		break;
	case 0x03:
		CPU_AL = 0x00;
		dev_flag = CPU_DL;
		break;
	case 0xd0:
	case 0xd1:
	case 0xd2:
	case 0xd3:
	case 0xd4:
	case 0xd5:
	case 0xd6:
	case 0xd7:
	case 0xdc:
	case 0xdd:
	case 0xde:
	case 0xdf:
		// DIET v1.43e
//		CPU_AX = 1;
		CPU_AL = 0xff;
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
//		CPU_AX = 1;
		CPU_AL = 0xff;
		break;
	}
}

int get_country_info(country_info_t *ci, LCID locale = LOCALE_USER_DEFAULT)
{
	char LCdata[80];
	
	ZeroMemory(ci, offsetof(country_info_t, reserved));
	GetLocaleInfoA(locale, LOCALE_ICURRDIGITS, LCdata, sizeof(LCdata));
	ci->currency_dec_digits = atoi(LCdata);
	GetLocaleInfoA(locale, LOCALE_ICURRENCY, LCdata, sizeof(LCdata));
	ci->currency_format = *LCdata - '0';
	GetLocaleInfoA(locale, LOCALE_IDATE, LCdata, sizeof(LCdata));
	ci->date_format = *LCdata - '0';
	GetLocaleInfoA(locale, LOCALE_SCURRENCY, LCdata, sizeof(LCdata));
	memcpy(&ci->currency_symbol, LCdata, 4);
	GetLocaleInfoA(locale, LOCALE_SDATE, LCdata, sizeof(LCdata));
	*ci->date_sep = *LCdata;
	GetLocaleInfoA(locale, LOCALE_SDECIMAL, LCdata, sizeof(LCdata));
	*ci->dec_sep = *LCdata;
	GetLocaleInfoA(locale, LOCALE_SLIST, LCdata, sizeof(LCdata));
	*ci->list_sep = *LCdata;
	GetLocaleInfoA(locale, LOCALE_STHOUSAND, LCdata, sizeof(LCdata));
	*ci->thou_sep = *LCdata;
	GetLocaleInfoA(locale, LOCALE_STIME, LCdata, sizeof(LCdata));
	*ci->time_sep = *LCdata;
	GetLocaleInfoA(locale, LOCALE_STIMEFORMAT, LCdata, sizeof(LCdata));
	if(my_strchr(LCdata, 'H') != NULL) {
		ci->time_format = 1;
	}
	ci->case_map.w.l = DUMMY_CASE_MAP; // dummy case map routine is at DUMMY_TOP + DUMMY_CASE_MAP
	ci->case_map.w.h = DUMMY_TOP >> 4;
	GetLocaleInfoA(locale, LOCALE_ICOUNTRY, LCdata, sizeof(LCdata));
	return atoi(LCdata);
}

int get_country_info(country_info_t *ci, USHORT usPrimaryLanguage, USHORT usSubLanguage)
{
	return get_country_info(ci, MAKELCID(MAKELANGID(usPrimaryLanguage, usSubLanguage), SORT_DEFAULT));
}

void set_country_info(country_info_t *ci, int size)
{
#if 0
	// locale information should not be modified in user application
	char LCdata[80];
	
	if(size >= 0x00 + 2) {
		memset(LCdata, 0, sizeof(LCdata));
		*LCdata = '0' + ci->date_format;
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_IDATE, LCdata);
	}
	if(size >= 0x02 + 5) {
		memset(LCdata, 0, sizeof(LCdata));
		memcpy(LCdata, &ci->currency_symbol, 4);
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SCURRENCY, LCdata);
	}
	if(size >= 0x07 + 2) {
		memset(LCdata, 0, sizeof(LCdata));
		*LCdata = *ci->thou_sep;
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_STHOUSAND, LCdata);
	}
	if(size >= 0x09 + 2) {
		memset(LCdata, 0, sizeof(LCdata));
		*LCdata = *ci->dec_sep;
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SDECIMAL, LCdata);
	}
	if(size >= 0x0b + 2) {
		memset(LCdata, 0, sizeof(LCdata));
		*LCdata = *ci->date_sep;
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SDATE, LCdata);
	}
	if(size >= 0x0d + 2) {
		memset(LCdata, 0, sizeof(LCdata));
		*LCdata = *ci->time_sep;
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_STIME, LCdata);
	}
	if(size >= 0x0f + 1) {
		memset(LCdata, 0, sizeof(LCdata));
		*LCdata = '0' + ci->currency_format;
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_ICURRENCY, LCdata);
	}
	if(size >= 0x10 + 1) {
		sprintf(LCdata, "%d", ci->currency_dec_digits);
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_ICURRDIGITS, LCdata);
	}
	if(size >= 0x11 + 1) {
		// FIXME: is time format always H/h:mm:ss ???
		if(ci->time_format & 1) {
			sprintf(LCdata, "H%cmm%css", *ci->time_sep, *ci->time_sep);
		} else {
			sprintf(LCdata, "h%cmm%css", *ci->time_sep, *ci->time_sep);
		}
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_STIMEFORMAT, LCdata);
	}
	if(size >= 0x12 + 4) {
		// 12h	DWORD	address of case map routine
		//		(FAR CALL, AL = character to map to upper case [>= 80h])
	}
	if(size >= 0x16 + 2) {
		memset(LCdata, 0, sizeof(LCdata));
		*LCdata = *ci->list_sep;
		SetLocaleInfoA(LOCALE_USER_DEFAULT, LOCALE_SLIST, LCdata);
	}
#endif
}

inline void msdos_int_21h_38h()
{
	if(CPU_AL == 0x00) {
		CPU_BX = get_country_info((country_info_t *)(mem + CPU_DS_BASE + CPU_DX));
		CPU_AL = CPU_BX < 0xff ? CPU_BL : 0xff;
	} else if(CPU_DX != 0xffff) {
		for(int i = 0;; i++) {
			if(country_table[i].code == (CPU_AL != 0xff ? CPU_AL : CPU_BX)) {
				CPU_BX = get_country_info((country_info_t *)(mem + CPU_DS_BASE + CPU_DX), country_table[i].usPrimaryLanguage, country_table[i].usSubLanguage);
				break;
			} else if(country_table[i].code == -1) {
				// get current coutry info
				CPU_BX = get_country_info((country_info_t *)(mem + CPU_DS_BASE + CPU_DX));
				break;
			}
		}
		CPU_AL = CPU_BX < 0xff ? CPU_BL : 0xff;
	} else {
		for(int i = 0;; i++) {
			if(country_table[i].code == (CPU_AL != 0xff ? CPU_AL : CPU_BX)) {
				country_info_t ci;
				get_country_info(&ci, country_table[i].usPrimaryLanguage, country_table[i].usSubLanguage);
				set_country_info(&ci, sizeof(ci));
				break;
			} else if(country_table[i].code == -1) {
				break;
			}
		}
	}
}

inline void msdos_int_21h_39h(int lfn)
{
	if(my_mkdir(msdos_trimmed_path((char *)(mem + CPU_DS_BASE + CPU_DX), lfn, 1))) {
		CPU_AX = msdos_error_code(_doserrno);
		CPU_SET_C_FLAG(1);
	} else {
		CPU_AX = lfn ? 0x00 : 0x05; // AX is destroyed
	}
}

inline void msdos_int_21h_3ah(int lfn)
{
	if(my_rmdir(msdos_trimmed_path((char *)(mem + CPU_DS_BASE + CPU_DX), lfn, 1))) {
		CPU_AX = msdos_error_code(_doserrno);
		CPU_SET_C_FLAG(1);
	} else {
		CPU_AX = lfn ? 0x00 : 0x05; // AX is destroyed
	}
}

inline void msdos_int_21h_3bh(int lfn)
{
	const char *path = msdos_trimmed_path((char *)(mem + CPU_DS_BASE + CPU_DX), lfn, 1);
	if(msdos_is_unc_path(path)) {
		CPU_AX = 3; // path not found
		CPU_SET_C_FLAG(1);
		return;
	}
	DWORD attr;
	if(((attr = MyGetFileAttributesA(path)) == INVALID_FILE_ATTRIBUTES) || !(attr & FILE_ATTRIBUTE_DIRECTORY)) {
		CPU_AX = 3; // must be 3 (path not found)
		CPU_SET_C_FLAG(1);
	} else {
		int drv = msdos_drive_number(path);
		cds_t *cds = (cds_t *)(mem + CDS_TOP + sizeof(cds_t) * drv);
		char cur_path[MAX_PATH];
		if(my_getdcwd(drv + 1, cur_path, MAX_PATH) != NULL) {
			my_strcpy_s(cds->path_name, sizeof(cds->path_name), msdos_short_path(cur_path));
		} else {
			my_snprintf(cds->path_name, sizeof(cds->path_name), "%c:\\", 'A' + drv);
		}
		if(drv == (_getdrive() - 1)) {
			my_chdir(path);
		}
		CPU_AX = 0x00; // AX isdestroyed
	}
}

inline void msdos_int_21h_3ch()
{
	const char *path = msdos_local_file_path((char *)(mem + CPU_DS_BASE + CPU_DX), 0);
	int attr = MyGetFileAttributesA(path);
	int fd = -1;
	int sio_port = 0;
	int lpt_port = 0;
	
	if(msdos_is_device_path(path)) {
		fd = msdos_fd_limit(msdos_open_device(path, _O_WRONLY | _O_BINARY, &sio_port, &lpt_port));
#ifdef ENABLE_DEBUG_OPEN_FILE
		if(fp_debug_log != NULL) {
			fprintf(fp_debug_log, "int21h_3ch\tfd=%d\tw\t%s\n", fd, path);
		}
#endif
	} else {
		fd = msdos_fd_limit(msdos_open(path, _O_RDWR | _O_BINARY | _O_CREAT | _O_TRUNC, 0x00));
#ifdef ENABLE_DEBUG_OPEN_FILE
		if(fp_debug_log != NULL) {
			fprintf(fp_debug_log, "int21h_3ch\tfd=%d\trw\t%s\n", fd, path);
		}
#endif
	}
	if(fd != -1) {
		if(attr == -1) {
			attr = msdos_file_attribute_create(CPU_CX) & ~FILE_ATTRIBUTE_READONLY;
		}
		MySetFileAttributesA(path, attr);
		CPU_AX = fd;
		msdos_file_handler_open(fd, path, _isatty(fd), 2, msdos_device_info(path), current_psp, sio_port, lpt_port);
		msdos_psp_set_file_table(fd, fd, current_psp);
	} else {
		CPU_AX = msdos_error_code(_doserrno);
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_3dh()
{
	const char *path = msdos_local_file_path((char *)(mem + CPU_DS_BASE + CPU_DX), 0);
	int mode = CPU_AL & 0x03;
	int fd = -1;
	int sio_port = 0;
	int lpt_port = 0;
	
	if(mode < 0x03) {
		if(msdos_is_device_path(path)) {
			fd = msdos_fd_limit(msdos_open_device(path, file_mode[mode].mode, &sio_port, &lpt_port));
		} else {
			fd = msdos_fd_limit(msdos_open(path, file_mode[mode].mode, CPU_AL));
		}
#ifdef ENABLE_DEBUG_OPEN_FILE
		if(fp_debug_log != NULL) {
			fprintf(fp_debug_log, "int21h_3dh\tfd=%d\t%s\t%s\n", fd, file_mode[mode].str, path);
		}
#endif
		if(fd != -1) {
			CPU_AX = fd;
			msdos_file_handler_open(fd, path, _isatty(fd), mode, msdos_device_info(path), current_psp, sio_port, lpt_port);
			sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
			sft->open_mode = CPU_AL;
			if(CPU_AL & 0x80) {
				sft->dev_info |= 0x1000;
			}
			msdos_psp_set_file_table(fd, fd, current_psp);
		} else {
			CPU_AX = msdos_error_code(_doserrno);
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x0c;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_3eh()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		// AL is destroyed with pre-close refcount from sft
		// AH is preserved because some versions of Multiplan had a bug which depended on AH being preserved
		CPU_AL = 0;
		for(int i = 0; i < process->max_files; i++) {
			if(msdos_psp_get_file_table(i, current_psp) == CPU_BX) {
				CPU_AL++;
			}
		}
		if(!msdos_file_handler_close(fd)) {
			_close(fd);
		}
		msdos_psp_set_file_table(CPU_BX, 0x0ff, current_psp);
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

DWORD WINAPI msdos_int_21h_3fh_thread(LPVOID)
{
	UINT8 *buf = mem + CPU_DS_BASE_in_service + CPU_DX_in_service;
	int max = CPU_CX_in_service;
	int p = 0;
	
	while(max > p) {
		int chr = msdos_getch(0x21, 0x3f);
		
		if(ctrl_break_pressed || ctrl_c_pressed) {
			p = 0;
			buf[p++] = 0x0d;
			if(max > p) {
				buf[p++] = 0x0a;
			}
			process_t *process = msdos_process_info_get(current_psp);
			int fd = msdos_psp_get_file_table(1, current_psp);
			if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
				// output 03h (ETX) when stdout is redirected to file
				msdos_putch(0x03, 0x21, 0x3f);
			} else {
				// output ^C
				msdos_putch(0x5e, 0x21, 0x3f);
				msdos_putch(0x43, 0x21, 0x3f);
				pcbios_clear_key_buffer();
			}
			msdos_putch(0x0d, 0x21, 0x3f);
			msdos_putch(0x0a, 0x21, 0x3f);
			break;
		} else if(chr == 0x00) {
			// skip 2nd byte
			while((chr = msdos_getch(0x21, 0x3f)) == 0x00) {
			}
		} else if(chr == 0x08) {
			// back space
			if(p > 0) {
				p--;
				if(msdos_ctrl_code_check(buf[p], 0x21, 0x3f)) {
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
				} else if(p > 0 && msdos_kanji_2nd_byte_check(buf, p)) {
					p--;
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
				} else {
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
				}
			}
		} else if(chr == 0x0d) {
			// carriage return
			buf[p++] = 0x0d;
			if(max > p) {
				buf[p++] = 0x0a;
			}
			msdos_putch('\n', 0x21, 0x3f);
			break;
		} else if(chr == 0x1b) {
			// escape
			while(p > 0) {
				p--;
				if(msdos_ctrl_code_check(buf[p], 0x21, 0x3f)) {
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
				} else {
					msdos_putch(0x08, 0x21, 0x3f);
					msdos_putch(0x20, 0x21, 0x3f);
					msdos_putch(0x08, 0x21, 0x3f);
				}
			}
		} else {
			buf[p++] = chr;
			msdos_putch(chr, 0x21, 0x3f);
		}
	}
	CPU_AX_in_service = p;
	
	if(ctrl_break_pressed) {
		ctrl_break_detected = true;
		ctrl_break_pressed = false;
	}
	if(ctrl_c_pressed) {
		ctrl_c_detected = true;
		ctrl_c_pressed = false;
	}
	service_exit = true;
	return(0);
}

inline void msdos_int_21h_3fh()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		if(file_mode[file_handler[fd].mode].in) {
			if(file_handler[fd].atty) {
				// BX is stdin or is redirected to stdin
				if(CPU_CX != 0) {
					if(use_service_thread && !in_service && !in_service_29h &&
					   *(UINT16 *)(mem + 4 * 0x29 + 0) == (IRET_SIZE + 5 * 0x29) &&
					   *(UINT16 *)(mem + 4 * 0x29 + 2) == (IRET_TOP >> 4)) {
						// msdos_putch() will be used in this service
						// if int 29h is hooked, run this service in main thread to call int 29h
						start_service_loop(msdos_int_21h_3fh_thread);
					} else {
						prepare_service_loop();
						msdos_int_21h_3fh_thread(NULL);
						cleanup_service_loop();
						REQUEST_HARDWRE_UPDATE();
					}
				} else {
					CPU_AX = 0;
				}
			} else {
				if(CPU_CX != 0) {
#if defined(HAS_I386)
					if(CPU_STAT_PM && (CPU_CR0 & CPU_CR0_PG)) {
						UINT32 addr = CPU_DS_BASE + CPU_DX;
						int count = CPU_CX;
						int total = 0;
						int page_count = min(count, 0x1000 - (addr & 0xfff));
						
						while(count > 0) {
							// Mr.cracyc's original code considered the page fault
							int page_total = msdos_read(process, fd, mem + CPU_TRANS_PAGING_ADDR(addr), page_count);
							if(page_total < 0) {
								if(total == 0) {
									total = -1;
								}
								break;
							}
							total += page_total;
							if(page_total != page_count) {
								break;
							}
							addr += page_total;
							count -= page_total;
							page_count = min(count, 0x1000);
						}
						if(total < 0) {
							CPU_AX = msdos_error_code(_doserrno);
							CPU_SET_C_FLAG(1);
						} else {
							CPU_AX = total;
						}
					} else
#endif
					{
						int res = msdos_read(process, fd, mem + CPU_DS_BASE + CPU_DX, CPU_CX);
						if(res < 0) {
							CPU_AX = msdos_error_code(_doserrno);
							CPU_SET_C_FLAG(1);
						} else {
							CPU_AX = res;
						}
					}
				} else {
					CPU_AX = 0;
				}
			}
		} else {
			CPU_AX = 0x05;
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_40h()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		if(file_mode[file_handler[fd].mode].out) {
			if(CPU_CX) {
				if(file_handler[fd].atty) {
					// BX is stdout/stderr or is redirected to stdout
					for(int i = 0; i < CPU_CX; i++) {
						msdos_putch_noredir(mem[CPU_DS_BASE + CPU_DX + i], 0x21, 0x40);
					}
					msdos_check_ctrl_break();
					CPU_AX = CPU_CX;
				} else {
					int res = msdos_write(fd, mem + CPU_DS_BASE + CPU_DX, CPU_CX);
					if(res < 0) {
						CPU_AX = msdos_error_code(_doserrno);
						CPU_SET_C_FLAG(1);
					} else {
						CPU_AX = res;
					}
				}
			} else {
				UINT32 pos = _tell(fd);
				_lseek(fd, 0, SEEK_END);
				UINT32 size = _tell(fd);
				if(pos < size) {
					_lseek(fd, pos, SEEK_SET);
					SetEndOfFile((HANDLE)_get_osfhandle(fd));
				} else {
					for(UINT32 i = size; i < pos; i++) {
						UINT8 tmp = 0;
						if(msdos_write(fd, &tmp, 1) < 0) {
							CPU_AX = msdos_error_code(_doserrno);
							CPU_SET_C_FLAG(1);
							return;
						}
					}
					_lseek(fd, pos, SEEK_SET);
				}
				CPU_AX = 0;
			}
		} else {
			CPU_AX = 0x05;
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_41h(int lfn)
{
	if(my_remove(msdos_trimmed_path((char *)(mem + CPU_DS_BASE + CPU_DX), lfn))) {
		// When the file is currently open, this function does not fail. (In DR-DOS case, it fails)
		// In this time, the file is deleted but the handle is not closed.
		// Here I only clear the sharing violation error though the file cannot be deleted.
		if(_doserrno != ERROR_SHARING_VIOLATION) {
			CPU_AX = msdos_error_code(_doserrno);
			CPU_SET_C_FLAG(1);
		}
	}
}

inline void msdos_int_21h_42h()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		if(CPU_AL < 0x03) {
			static const int ptrname[] = { SEEK_SET, SEEK_CUR, SEEK_END };
			_lseek(fd, (CPU_CX << 16) | CPU_DX, ptrname[CPU_AL]);
			UINT32 pos = _tell(fd);
			CPU_AX = pos & 0xffff;
			CPU_DX = (pos >> 16);
		} else {
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_43h(int lfn)
{
	const char *path = msdos_local_file_path((char *)(mem + CPU_DS_BASE + CPU_DX), lfn);
	int attr;
	
	if(!lfn && CPU_AL > 2) {
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		return;
	}
	switch(lfn ? CPU_BL : CPU_AL) {
	case 0x00:
		if((attr = MyGetFileAttributesA(path)) != -1) {
			CPU_CX = (UINT16)msdos_file_attribute_create((UINT16)attr);
			CPU_AX = lfn ? 0x00 : CPU_CX; // undocumented
		} else {
			CPU_AX = msdos_error_code(GetLastError());
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01:
		if(MySetFileAttributesA(path, msdos_file_attribute_create(CPU_CX))) {
			CPU_AX = lfn ? 0x00 : 0x0202; // AX is destroyed
		} else {
			CPU_AX = msdos_error_code(GetLastError());
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x02:
		{
			DWORD compressed_size = 0, file_size = 0;
			DWORD error = 0;
			HANDLE hFile = MyCreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
			if(hFile != INVALID_HANDLE_VALUE) {
				WIN32_FILE_ATTRIBUTE_DATA tFileInfo;
				file_size = GetFileSize(hFile, &tFileInfo.nFileSizeHigh);
				if(file_size == INVALID_FILE_SIZE) {
					error = GetLastError();
				}
				CloseHandle(hFile);
				compressed_size = file_size; // temporary
				
				if(is_win2k_or_later) {
					typedef DWORD (WINAPI* GetCompressedFileSizeWFunction)(LPCWSTR, LPDWORD);
					typedef DWORD (WINAPI* GetCompressedFileSizeAFunction)(LPCSTR, LPDWORD);
					static GetCompressedFileSizeWFunction lpfnGetCompressedFileSizeW = NULL;
					static GetCompressedFileSizeAFunction lpfnGetCompressedFileSizeA = NULL;
					static bool initialized = false;
					
					if(!initialized) {
						HMODULE hLibrary = GetModuleHandleA("Kernel32.dll");
						if(hLibrary != NULL) {
							lpfnGetCompressedFileSizeW = reinterpret_cast<GetCompressedFileSizeWFunction>(::GetProcAddress(hLibrary, "GetCompressedFileSizeW"));
							lpfnGetCompressedFileSizeA = reinterpret_cast<GetCompressedFileSizeAFunction>(::GetProcAddress(hLibrary, "GetCompressedFileSizeA"));
						}
						initialized = true;
					}
					WCHAR wcFilePath[1024];
					UINT uCodePage = GetFileApisCP();
					
					if(msdos_need_to_resolve_path(path, uCodePage)) {
						if(lpfnGetCompressedFileSizeW != NULL) {
							msdos_resolve_mb_path_to_wide(path, wcFilePath, 1024, uCodePage);
							if((compressed_size = lpfnGetCompressedFileSizeW(wcFilePath, NULL)) == INVALID_FILE_SIZE) {
								error = GetLastError();
							}
						}
					} else {
						if(lpfnGetCompressedFileSizeA != NULL) {
							if((compressed_size = lpfnGetCompressedFileSizeA(path, NULL)) == INVALID_FILE_SIZE) {
								error = GetLastError();
							}
						}
					}
				}
			} else {
				compressed_size = INVALID_FILE_SIZE;
				error = GetLastError();
			}
			if(compressed_size != INVALID_FILE_SIZE) {
				if(compressed_size != 0) {
//					HANDLE hFile = MyCreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
//					if(hFile != INVALID_HANDLE_VALUE) {
//						file_size = GetFileSize(hFile, NULL);
//						CloseHandle(hFile);
//					}
					if(compressed_size == file_size) {
						DWORD sectors_per_cluster, bytes_per_sector, free_clusters, total_clusters;
						// this isn't correct if the file is in the NTFS MFT
						if(GetDiskFreeSpaceA(MyGetVolumePathNameA(path), &sectors_per_cluster, &bytes_per_sector, &free_clusters, &total_clusters)) {
							compressed_size = ((compressed_size - 1) | (sectors_per_cluster * bytes_per_sector - 1)) + 1;
						}
					}
				}
				CPU_AX = LOWORD(compressed_size);
				CPU_DX = HIWORD(compressed_size);
			} else {
				CPU_AX = msdos_error_code(error);
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x03:
	case 0x05:
	case 0x07:
		if(lfn) {
			HANDLE hFile = MyCreateFileA(path, FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
			if(hFile != INVALID_HANDLE_VALUE) {
				FILETIME local, time;
				DosDateTimeToFileTime(CPU_DI, /*CPU_BL == 5 ? 0 : */CPU_CX, &local);
				if(CPU_BL == 7) {
					ULARGE_INTEGER hund;
					hund.LowPart = local.dwLowDateTime;
					hund.HighPart = local.dwHighDateTime;
					hund.QuadPart += (ULONGLONG)CPU_SI * 100000;
					local.dwLowDateTime = hund.LowPart;
					local.dwHighDateTime = hund.HighPart;
				}
				LocalFileTimeToFileTime(&local, &time);
				if(!SetFileTime(hFile, CPU_BL == 0x07 ? &time : NULL,
						       CPU_BL == 0x05 ? &time : NULL,
						       CPU_BL == 0x03 ? &time : NULL)) {
					CPU_AX = msdos_error_code(GetLastError());
					CPU_SET_C_FLAG(1);
				}
				CloseHandle(hFile);
			} else {
				CPU_AX = msdos_error_code(GetLastError());
				CPU_SET_C_FLAG(1);
			}
		} else {
			// 214303 DR DOS 3.41+ internal - Set Access Rights And Password
			// 214305 DR DOS 5.0-6.0 internal - Set Extended File Attributes
			// 214307 DR DOS 6.0 - Set File Owner
//			unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x04:
	case 0x06:
	case 0x08:
		if(lfn) {
			WIN32_FILE_ATTRIBUTE_DATA fad;
			HANDLE hFile = MyCreateFileA(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
			if(hFile != INVALID_HANDLE_VALUE) {
				if(GetFileTime(hFile, &fad.ftCreationTime, &fad.ftLastAccessTime, &fad.ftLastWriteTime)) {
					FILETIME *time, local;
					time = (CPU_BL == 0x04) ? &fad.ftLastWriteTime :
					       (CPU_BL == 0x06) ? &fad.ftLastAccessTime :
					                          &fad.ftCreationTime;
					FileTimeToLocalFileTime(time, &local);
					FileTimeToDosDateTime(&local, &CPU_DI, &CPU_CX);
					if(CPU_BL == 0x08) {
						ULARGE_INTEGER hund;
						hund.LowPart = local.dwLowDateTime;
						hund.HighPart = local.dwHighDateTime;
						hund.QuadPart /= 100000;
						CPU_SI = (UINT16)(hund.QuadPart % 200);
					}
				} else {
					CPU_AX = msdos_error_code(GetLastError());
					CPU_SET_C_FLAG(1);
				}
				CloseHandle(hFile);
			} else {
				CPU_AX = msdos_error_code(GetLastError());
				CPU_SET_C_FLAG(1);
			}
		} else {
			// 214304 DR DOS 5.0-6.0 internal - Get Encrypted Password
			// 214306 DR DOS 6.0 - Get File Owner
//			unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0xff:
		if(!lfn && CPU_BP == 0x5053) {
			if(CPU_CL == 0x39) {
				msdos_int_21h_39h(1);
				break;
			} else if(CPU_CL == 0x56) {
				msdos_int_21h_56h(1);
				break;
			}
		}
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = lfn ? 0x7100 : 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_44h()
{
	static UINT16 iteration_count = 0;
	
	process_t *process;
	int fd = 0, drv = 0;
	CPINFO info;
	PAIR32 device;
	
	switch(CPU_AL) {
	case 0x00:
	case 0x01:
	case 0x02:
	case 0x03:
	case 0x06:
	case 0x07:
	case 0x0a:
		process = msdos_process_info_get(current_psp);
		fd = msdos_psp_get_file_table(CPU_BX, current_psp);
		if(fd >= process->max_files || !file_handler[fd].valid) {
			CPU_AX = 0x06;
			CPU_SET_C_FLAG(1);
			return;
		}
		break;
	case 0x04:
	case 0x05:
	case 0x08:
	case 0x09:
	case 0x0e:
	case 0x0f:
		drv = (CPU_BL ? CPU_BL : _getdrive()) - 1;
		if(!msdos_is_valid_drive(drv)) {
			// invalid drive
			CPU_AX = 0x0f;
			CPU_SET_C_FLAG(1);
			return;
		}
		break;
	}
	switch(CPU_AL) {
	case 0x00: // Get Device Information
		CPU_DX = file_handler[fd].info;
		break;
	case 0x01: // Set Device Information
		if(CPU_DH != 0) {
//			CPU_AX = 0x0d; // data invalid
//			CPU_SET_C_FLAG(1);
			file_handler[fd].info = CPU_DX;
		} else {
			file_handler[fd].info &= 0xff00;
			file_handler[fd].info |= CPU_DL;
		}
		break;
	case 0x02: // Read From Character Device Control Channel
		if(my_strstr(file_handler[fd].path, "EMMXXXX0") != NULL && support_ems) {
			// from DOSBox
			switch(*(UINT8 *)(mem + CPU_DS_BASE + CPU_DX)) {
			case 0x00:
				if(CPU_CX >= 6) {
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = 0x0023;
					*(UINT32 *)(mem + CPU_DS_BASE + CPU_DX + 2) = 0x0000;
					CPU_AX = 6; // number of bytes actually read
				} else {
					CPU_AX = 0x0d; // data invalid
					CPU_SET_C_FLAG(1);
				}
				break;
			case 0x01:
				if(CPU_CX >= 6) {
					*(UINT16 *)(mem + XMS_TOP + 0x18 + 0x000) = 0x0004;	// flags
					*(UINT16 *)(mem + XMS_TOP + 0x18 + 0x002) = 0x019d;	// size of this structure
					*(UINT16 *)(mem + XMS_TOP + 0x18 + 0x004) = 0x0001;	// version 1.0
					*(UINT32 *)(mem + XMS_TOP + 0x18 + 0x006) = 0x00000000;	// reserved
					for(int addr = 0, ofs = 0x00a; addr < 0x100000; addr += 0x4000, ofs += 6) {
						if(addr >= EMS_TOP && addr < EMS_TOP + EMS_SIZE) {
							int page = (addr - EMS_TOP) / 0x4000;
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 0) = 0x03;	// frame type: EMS frame in 64k page
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 1) = 0xff;	// owner: NONE
							*(UINT16 *)(mem + XMS_TOP + 0x18 + ofs + 2) = 0x7fff;	// no logical page number
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 4) = page;	// physical EMS page number
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 5) = 0x00;	// flags: EMS frame
						} else {
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 0) = 0x00;	// frame type: NONE
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 1) = 0xff;	// owner: NONE
							*(UINT16 *)(mem + XMS_TOP + 0x18 + ofs + 2) = 0xffff;	// non-EMS frame
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 4) = 0xff;	// EMS page number (NONE)
							*(UINT8  *)(mem + XMS_TOP + 0x18 + ofs + 5) = 0xaa;	// flags: direct mapping
						}
					}
					*(UINT8  *)(mem + XMS_TOP + 0x18 + 0x18a) = 0x74;	// ??
					*(UINT8  *)(mem + XMS_TOP + 0x18 + 0x18b) = 0x00;	// no UMB descriptors following
					*(UINT8  *)(mem + XMS_TOP + 0x18 + 0x18c) = 0x01;	// 1 EMS handle info record
					*(UINT16 *)(mem + XMS_TOP + 0x18 + 0x17d) = 0x0000;	// system handle
					*(UINT32 *)(mem + XMS_TOP + 0x18 + 0x18f) = 0x00000000;	// handle name
					*(UINT32 *)(mem + XMS_TOP + 0x18 + 0x193) = 0x00000000;	// handle name
					*(UINT16 *)(mem + XMS_TOP + 0x18 + 0x197) = 0x0001;	// system handle
					*(UINT32 *)(mem + XMS_TOP + 0x18 + 0x199) = 0x00110000;	// physical address
					
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = 0x0018;
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2) = XMS_TOP >> 4;
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 4) = 0x0001; // version 1.0
					CPU_AX = 6; // number of bytes actually read
				} else {
					CPU_AX = 0x0d; // data invalid
					CPU_SET_C_FLAG(1);
				}
				break;
			case 0x02:
				if(CPU_CX >= 2) {
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_DX + 0) = 0x40; // EMS 4.0
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_DX + 1) = 0x00;
					CPU_AX = 2; // number of bytes actually read
				} else {
					CPU_AX = 0x0d; // data invalid
					CPU_SET_C_FLAG(1);
				}
				break;
			case 0x03:
				if(CPU_CX >= 4) {
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = MAX_EMS_PAGES * 16; // max size (kb)
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2) = 0x0080; // min size (kb)
					CPU_AX = 4; // number of bytes actually read
				} else {
					CPU_AX = 0x0d; // data invalid
					CPU_SET_C_FLAG(1);
				}
				break;
			default:
				CPU_AX = 0x01; // function number invalid
				CPU_SET_C_FLAG(1);
			}
		} else if(my_strstr(file_handler[fd].path, "CONFIG$") != NULL) {
			if(CPU_CX >= 5) {
				memset(mem + CPU_DS_BASE + CPU_DX, 0, 5);
				CPU_AX = 5; // number of bytes actually read
			} else {
				CPU_AX = 0x0d; // data invalid
				CPU_SET_C_FLAG(1);
			}
		} else {
//			memset(mem + CPU_DS_BASE + CPU_DX, 0, CPU_CX);
//			CPU_AX = CPU_CX;
			CPU_AX = 0x05; // access denied
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x03: // Write To Character Device Control Channel
		// if installed device, send driver request
		device = dos_get_device(file_handler[fd].path);
		if(device.dw && (file_handler[fd].info & DOS_DEVATTR_IOCTL)){
			PAIR32 buffer;
			WORD length = CPU_CX;
			buffer.w.h = CPU_DS;
			buffer.w.l = CPU_DX;
			WORD status = DosDriverRequest(device, buffer, &length, DOS_DEVCMD_IOCTL_WRITE);
			if(status & DOS_DEVSTAT_ERROR){
				CPU_AX = status & 0xff;
				CPU_SET_C_FLAG(1);
			}
			else{
				CPU_AX = length;
			}
		}
		else{
			// if dummy device, return success
//			CPU_AX = 0x05;
//			CPU_SET_C_FLAG(1);
			CPU_AX = 0x00; // success
		}
		break;
	case 0x04: // Read From Block Device Control Channel
	case 0x05: // Write To Block Device Control Channel
		CPU_AX = 0x05;
		CPU_SET_C_FLAG(1);
		break;
	case 0x06: // Get Input Status
		if(file_mode[file_handler[fd].mode].in) {
			if(file_handler[fd].atty) {
				CPU_AL = msdos_kbhit() ? 0xff : 0x00;
			} else {
				CPU_AL = eof(fd) ? 0x00 : 0xff;
			}
		} else {
			CPU_AL = 0x00;
		}
		break;
	case 0x07: // Get Output Status
		// EMM386 is never busy on output
		if(my_strstr(file_handler[fd].path, "EMMXXXX0") != NULL && support_ems) {
			CPU_AL = 0xff;
		} else if(file_mode[file_handler[fd].mode].out) {
			CPU_AL = 0xff;
		} else {
			CPU_AL = 0x00;
		}
		break;
	case 0x08: // Check If Block Device Removable
		if(msdos_is_removable_drive(drv) || msdos_is_cdrom_drive(drv)) {
			// removable drive
			CPU_AX = 0x00;
		} else {
			// fixed drive
			CPU_AX = 0x01;
		}
		break;
	case 0x09: // Check If Block Device Remote
		if(msdos_is_remote_drive(drv)) {
			// remote drive
			CPU_DX = 0x1000;
		} else if(msdos_is_subst_drive(drv)) {
			// subst drive
			CPU_DX = 0x8000;
		} else {
			// local drive
			CPU_DX = 0x0000;
		}
		break;
	case 0x0a: // Check If Handle Is Remote
		if(!(file_handler[fd].info & 0x8000) && msdos_is_remote_drive(msdos_drive_number(file_handler[fd].path))) {
			CPU_DX = 0x8000;
		} else {
			CPU_DX = 0x0000;
		}
		break;
	case 0x0b: // Set Sharing Retry Count
		if(CPU_CX != 0) {
			sharing_retry_delay = CPU_CX;
		}
		if(CPU_DX != 0) {
			sharing_retry_count = CPU_DX;
		}
		break;
	case 0x0c: // Generic Character Device Request
		if(CPU_CL == 0x45) {
			// set iteration (retry) count
			iteration_count = *(UINT8 *)(mem + CPU_DS_BASE + CPU_DX);
		} else if(CPU_CL == 0x4a) {
			// select code page
			active_code_page = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2);
			msdos_nls_tables_update();
		} else if(CPU_CL == 0x4c) {
			// start code-page preparation
			int ids[3] = {437, 0, 0}; // 437: US English
			int count = 1, offset = 0;
			if(active_code_page != 437) {
				ids[count++] = active_code_page;
			}
			if(system_code_page != 437 && system_code_page != active_code_page) {
				ids[count++] = system_code_page;
			}
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = 0;
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = 2 + 2 * count;
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = count;
			for(int i = 0; i < count; i++) {
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = ids[i];
			}
		} else if(CPU_CL == 0x4d) {
			// end code-page preparation
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = 2;
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2) = active_code_page;
		} else if(CPU_CL == 0x5f) {
			// set display information
			if(*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x02) >= 14) {
				int cur_width  = *(UINT16 *)(mem + 0x44a) + 0;
				int cur_height = *(UINT8  *)(mem + 0x484) + 1;
				int new_width  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0e);	// character columns
				int new_height = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x10);	// character rows
				
				if(cur_width != new_width || cur_height != new_height) {
					pcbios_set_console_size(new_width, new_height, true);
				}
			}
		} else if(CPU_CL == 0x65) {
			// get iteration (retry) count
			*(UINT8 *)(mem + CPU_DS_BASE + CPU_DX) = iteration_count;
		} else if(CPU_CL == 0x6a) {
			// query selected code page
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = 2; // FIXME
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2) = active_code_page;
			
			if(GetCPInfo(code_page_to_win32(active_code_page), &info) != 0 && info.MaxCharSize != 1) {
				for(int i = 0;; i++) {
					UINT8 lo = info.LeadByte[2 * i + 0];
					UINT8 hi = info.LeadByte[2 * i + 1];
					
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 4 + 4 * i + 0) = lo;
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 4 + 4 * i + 2) = hi;
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) + 4;
					
					if(lo == 0 && hi == 0) {
						break;
					}
				}
			}
		} else if(CPU_CL == 0x6b) {
			// query prepare list
			int ids[3] = {437, 0, 0}; // 437: US English
			int count = 1, offset = 0;
			if(active_code_page != 437) {
				ids[count++] = active_code_page;
			}
			if(system_code_page != 437 && system_code_page != active_code_page) {
				ids[count++] = system_code_page;
			}
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = 2 * (2 + 2 * count);
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = count;
			for(int i = 0; i < count; i++) {
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = ids[i];
			}
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = count;
			for(int i = 0; i < count; i++) {
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2 * (offset++)) = ids[i];
			}
		} else if(CPU_CL == 0x7f) {
			// get display information
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x00) = 0;	// level (0 for DOS 4.x-6.0)
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x01) = 0;	// reserved (0)
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x02) = 14;	// length of following data (14)
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x04) = 1;	// bit 0 set for blink, clear for intensity
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x06) = 1;	// mode type (1=text, 2=graphics)
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x07) = 0;	// reserved (0)
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x08) = 4;	// 4 bits per pixel
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0a) =  8 * (*(UINT16 *)(mem + 0x44a) + 0);	// pixel columns
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0c) = 16 * (*(UINT8  *)(mem + 0x484) + 1);	// pixel rows
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0e) = *(UINT16 *)(mem + 0x44a) + 0;		// character columns
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x10) = *(UINT8  *)(mem + 0x484) + 1;		// character rows
		} else {
			unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01; // invalid function
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x0d: // Generic Block Device Request
		if(CPU_CL == 0x40) {
			// set device parameters
//		} else if(CPU_CL == 0x41) {
//			// write logical device track
//		} else if(CPU_CL == 0x42) {
//			// format and verify logical device track
		} else if(CPU_CL == 0x46) {
			// set volume serial number
		} else if(CPU_CL == 0x47) {
			// set access flag
//		} else if(CPU_CL == 0x48) {
//			// set media lock state
//		} else if(CPU_CL == 0x49) {
//			// eject media in drive
		} else if(CPU_CL == 0x4a) {
			// lock logical volume
		} else if(CPU_CL == 0x4b) {
			// lock physical volume
		} else if(CPU_CL == 0x60) {
			// get device parameters
			int drive_num = (CPU_BL ? CPU_BL : _getdrive()) - 1;
			
			if(pcbios_update_drive_param(drive_num, 1)) {
				drive_param_t *drive_param = &drive_params[drive_num];
				DISK_GEOMETRY *geo = &drive_param->geometry;
				
				*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0x07; // ???
				switch(geo->MediaType) {
				case F5_360_512:
				case F5_320_512:
				case F5_320_1024:
				case F5_180_512:
				case F5_160_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x00; // 320K/360K disk
					break;
				case F5_1Pt2_512:
				case F3_1Pt2_512:
				case F3_1Pt23_1024:
				case F5_1Pt23_1024:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x01; // 1.2M disk
					break;
				case F3_720_512:
				case F3_640_512:
				case F5_640_512:
				case F5_720_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x02; // 720K disk
					break;
				case F8_256_128:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x03; // single-density 8-inch disk
					break;
				case FixedMedia:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x05; // fixed disk
					break;
				case F3_1Pt44_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x07; // (DOS 3.3+) other type of block device, normally 1.44M floppy
					break;
				case F3_2Pt88_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x09; // (DOS 5+) 2.88M floppy
					break;
				default:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x05; // fixed disk
//					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x05; // (DOS 3.3+) other type of block device, normally 1.44M floppy
					break;
				}
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x02) = (geo->MediaType == FixedMedia) ? 0x01 : 0x00;
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x04) = (geo->Cylinders.QuadPart > 0xffff) ? 0xffff : geo->Cylinders.QuadPart;
				switch(geo->MediaType) {
				case F5_360_512:
				case F5_320_512:
				case F5_320_1024:
				case F5_180_512:
				case F5_160_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x06) = 0x01; // 320K/360K disk
					break;
				default:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x06) = 0x00; // other drive types
					break;
				}
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x00) = geo->BytesPerSector;
				*(UINT8  *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x02) = geo->SectorsPerTrack * geo->TracksPerCylinder;
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x03) = 0;
				*(UINT8  *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x05) = 0;
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x06) = 0;
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x08) = 0;
				switch(geo->MediaType) {
				case F5_320_512:	// floppy, double-sided, 8 sectors per track (320K)
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0a) = 0xff;
					break;
				case F5_160_512:	// floppy, single-sided, 8 sectors per track (160K)
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0a) = 0xfe;
					break;
				case F5_360_512:	// floppy, double-sided, 9 sectors per track (360K)
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0a) = 0xfd;
					break;
				case F5_180_512:	// floppy, single-sided, 9 sectors per track (180K)
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0a) = 0xfc;
					break;
				case F5_1Pt2_512:	// floppy, double-sided, 15 sectors per track (1.2M)
				case F3_1Pt2_512:
				case F3_720_512:	// floppy, double-sided, 9 sectors per track (720K,3.5")
				case F5_720_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0a) = 0xf9;
					break;
				case FixedMedia:	// hard disk
				case RemovableMedia:
				case Unknown:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0a) = 0xf8;
					break;
				default:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0a) = 0xf0;
					break;
				}
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0d) = geo->SectorsPerTrack;
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x0f) = 1;
				*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x11) = 0;
				*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x15) = geo->TracksPerCylinder * geo->Cylinders.QuadPart;
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07 + 0x1f) = geo->Cylinders.QuadPart;
				// 21h	BYTE	device type
				// 22h	WORD	device attributes (removable or not, etc)
			} else {
				CPU_AX = 0x0f; // invalid drive
				CPU_SET_C_FLAG(1);
			}
//		} else if(CPU_CL == 0x61) {
//			// read logical device track
//		} else if(CPU_CL == 0x62) {
//			// verify logical device track
		} else if(CPU_CL == 0x66) {
			// get volume serial number
			char path[] = "A:\\";
			char volume_label[MAX_PATH];
			DWORD serial_number = 0;
			char file_system[MAX_PATH];
			
			path[0] = 'A' + (CPU_BL ? CPU_BL : _getdrive()) - 1;
			
			if(GetVolumeInformationA(path, volume_label, MAX_PATH, &serial_number, NULL, NULL, file_system, MAX_PATH)) {
				*(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0;
				*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x02) = serial_number;
				memset(mem + CPU_DS_BASE + CPU_SI + 0x06, 0x20, 11);
				memcpy(mem + CPU_DS_BASE + CPU_SI + 0x06, volume_label, min(strlen(volume_label), 11));
				memset(mem + CPU_DS_BASE + CPU_SI + 0x11, 0x20,  8);
				memcpy(mem + CPU_DS_BASE + CPU_SI + 0x11, file_system, min(strlen(file_system), 8));
			} else {
				CPU_AX = 0x0f; // invalid drive
				CPU_SET_C_FLAG(1);
			}
		} else if(CPU_CL == 0x67) {
			// get access flag
			*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0;
			*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 1;
		} else if(CPU_CL == 0x68) {
			// sense media type
			int drive_num = (CPU_BL ? CPU_BL : _getdrive()) - 1;
			
			if(pcbios_update_drive_param(drive_num, 1)) {
				drive_param_t *drive_param = &drive_params[drive_num];
				DISK_GEOMETRY *geo = &drive_param->geometry;
				
				switch(geo->MediaType) {
				case F3_720_512:
				case F5_720_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0x01;
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x02;
					break;
				case F3_1Pt44_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0x01;
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x07;
					break;
				case F3_2Pt88_512:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0x01;
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x09;
					break;
				default:
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0x00;
					*(UINT8 *)(mem + CPU_DS_BASE + CPU_SI + 0x01) = 0x00; // ???
					break;
				}
			} else {
				CPU_AX = 0x0f; // invalid drive
				CPU_SET_C_FLAG(1);
			}
		} else if(CPU_CL == 0x6a) {
			// unlock logical volume
		} else if(CPU_CL == 0x6b) {
			// unlock physical volume
//		} else if(CPU_CL == 0x6c) {
//			// get lock flag
//		} else if(CPU_CL == 0x6d) {
//			// enumerate open files
//		} else if(CPU_CL == 0x6e) {
//			// find swap file
//		} else if(CPU_CL == 0x6f) {
//			// get drive map information
//		} else if(CPU_CL == 0x70) {
//			// get current lock state
//		} else if(CPU_CL == 0x71) {
//			// get first cluster
		} else {
			unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01; // invalid function
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x0e: // Get Lgical Drive Map
		CPU_AL = 0;
		break;
	case 0x0f: // Set Logical Drive Map
		break;
	case 0x10: // Query Generic IOCTRL Capability (Handle)
		switch(CPU_CL) {
		case 0x45:
		case 0x4a:
		case 0x4c:
		case 0x4d:
		case 0x65:
		case 0x6a:
		case 0x6b:
		case 0x7f:
			CPU_AX = 0x0000; // supported
			break;
		default:
			CPU_AL = 0x01; // ioctl capability not available
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x11: // Query Generic IOCTRL Capability (Drive)
		switch(CPU_CL) {
		case 0x40:
		case 0x46:
		case 0x4a:
		case 0x4b:
		case 0x60:
		case 0x66:
		case 0x67:
		case 0x68:
		case 0x6a:
		case 0x6b:
			if(CPU_CH == 0x00 || CPU_CH == 0x01 || CPU_CH == 0x03 || CPU_CH == 0x05) {
				// CH = 00h	Unknown
				// CH = 01h	COMn:
				// CH = 03h	CON
				// CH = 05h	LPTn:
				CPU_AX = 0x0000; // supported
				break;
			}
		default:
			CPU_AL = 0x01; // ioctl capability not available
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x12: // DR DOS 5.0-6.0 - Determine DOS Type
	case 0x14: // DR DOS 5.0-6.0 - Set Global Password
	case 0x16: // DR DOS 5.0-6.0 - History Buffer, Share, And Hiload Control
	case 0x51: // Concurrent DOS v3.2+ - Installation Check
	case 0x52: // DR DOS 3.41+ - Determine DOS tTpe/Get DR DOS Version
	case 0x54: // DR DOS 3.41+ - Set Global Password
	case 0x56: // DR DOS 5.0+ - History Buffer Control
	case 0x57: // DR DOS 5.0-6.0 - Share/Hiload Control
	case 0x58: // DR DOS 5.0+ internal - Get Pointer To Internal Variable Table
	case 0x59: // DR Multiuser DOS 5.0 - API
		CPU_AX = 0x01; // this is not DR-DOS
		CPU_SET_C_FLAG(1);
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_45h()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		int dup_fd = msdos_fd_limit(_dup(fd));
		if(dup_fd != -1) {
			CPU_AX = dup_fd;
			msdos_file_handler_dup(dup_fd, fd, current_psp);
//			msdos_psp_set_file_table(dup_fd, fd, current_psp);
			msdos_psp_set_file_table(dup_fd, dup_fd, current_psp);
		} else {
			CPU_AX = msdos_error_code(_doserrno);
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_46h()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	int dup_fd = CPU_CX;
	int tmp_fd = msdos_psp_get_file_table(CPU_CX, current_psp);
	
	if(CPU_BX == CPU_CX) {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	} else if(fd < process->max_files && file_handler[fd].valid && dup_fd < process->max_files) {
		if(tmp_fd < process->max_files && file_handler[tmp_fd].valid) {
			if(!msdos_file_handler_close(tmp_fd)) {
				_close(tmp_fd);
			}
			msdos_psp_set_file_table(dup_fd, 0x0ff, current_psp);
		}
		if(_dup2(fd, dup_fd) != -1) {
			msdos_file_handler_dup(dup_fd, fd, current_psp);
//			msdos_psp_set_file_table(dup_fd, fd, current_psp);
			msdos_psp_set_file_table(dup_fd, dup_fd, current_psp);
		} else {
			CPU_AX = msdos_error_code(_doserrno);
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_47h(int lfn)
{
	char path[MAX_PATH];
	
	if(CPU_DL < 26 && my_getdcwd(CPU_DL, path, MAX_PATH) != NULL) {
		if(!lfn) {
			my_strcpy_s(path, sizeof(path), msdos_short_path(path));
		} else {
			MyGetLongPathNameA(path, path, MAX_PATH);
		}
		if(path[1] == ':') {
			// the returned path does not include a drive or the initial backslash
			strcpy((char *)(mem + CPU_DS_BASE + CPU_SI), path + 3);
		} else {
			strcpy((char *)(mem + CPU_DS_BASE + CPU_SI), path);
		}
		CPU_AX = 0x0100; // undocumented
	} else {
		CPU_AX = msdos_error_code(_doserrno);
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_48h()
{
	int seg, umb_linked;
	
	if((malloc_strategy & 0xf0) == 0x00) {
		// unlink UMB not to allocate memory in UMB
		if((umb_linked = msdos_mem_get_umb_linked()) != 0) {
			msdos_mem_unlink_umb();
		}
		if((seg = msdos_mem_alloc(first_mcb, CPU_BX)) != -1) {
			CPU_AX = seg;
		} else {
			CPU_AX = 0x08;
			CPU_BX = msdos_mem_get_free(first_mcb);
			CPU_SET_C_FLAG(1);
		}
		if(umb_linked != 0) {
			msdos_mem_link_umb();
		}
	} else if((malloc_strategy & 0xf0) == 0x40) {
		if((seg = msdos_mem_alloc(UMB_TOP >> 4, CPU_BX)) != -1) {
			CPU_AX = seg;
		} else {
			CPU_AX = 0x08;
			CPU_BX = msdos_mem_get_free(UMB_TOP >> 4);
			CPU_SET_C_FLAG(1);
		}
	} else if((malloc_strategy & 0xf0) == 0x80) {
		if((seg = msdos_mem_alloc(UMB_TOP >> 4, CPU_BX)) != -1) {
			CPU_AX = seg;
		} else if((seg = msdos_mem_alloc(first_mcb, CPU_BX)) != -1) {
			CPU_AX = seg;
		} else {
			CPU_AX = 0x08;
			CPU_BX = max(msdos_mem_get_free(UMB_TOP >> 4), msdos_mem_get_free(first_mcb));
			CPU_SET_C_FLAG(1);
		}
	}
}

inline void msdos_int_21h_49h()
{
	int mcb_seg = CPU_ES - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	
	if(mcb->mz == 'M' || mcb->mz == 'Z') {
		msdos_mem_free(CPU_ES, false);
		CPU_AX = CPU_ES - 1; // undocumented
	} else {
		CPU_AX = 0x09; // illegal memory block address
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_4ah()
{
	int mcb_seg = CPU_ES - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	int max_paragraphs;
	
	if(mcb->mz == 'M' || mcb->mz == 'Z') {
		if(!msdos_mem_realloc(CPU_ES, CPU_BX, &max_paragraphs, false)) {
			// change the owner of this memory block to current process
			mcb->psp = current_psp;
			// from DOSBox
			CPU_AX = CPU_ES;
		} else {
			if(limit_max_memory && max_paragraphs > 0x7fff) {
				msdos_mem_split(CPU_ES, 0x7fff);
				max_paragraphs = 0x7fff;
			}
			CPU_AX = 0x08;
			CPU_BX = max_paragraphs;
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x09; // illegal memory block address
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_4bh()
{
	char *command = (char *)(mem + CPU_DS_BASE + CPU_DX);
	
	switch(CPU_AL) {
	case 0x00:
	case 0x01:
		if(msdos_process_exec(command, (param_block_t *)(mem + CPU_ES_BASE + CPU_BX), CPU_AL)) {
			CPU_AX = 0x02;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x03:
		{
			int fd = my_open(command, _O_RDONLY | _O_BINARY);
#ifdef ENABLE_DEBUG_OPEN_FILE
			if(fp_debug_log != NULL) {
				fprintf(fp_debug_log, "int21h_4b03h\tfd=%d\tr\t%s\n", fd, command);
			}
#endif
			if(fd == -1) {
				CPU_AX = 0x02;
				CPU_SET_C_FLAG(1);
				break;
			}
			int file_size = _read(fd, file_buffer, sizeof(file_buffer));
			_close(fd);
			
			UINT16 *overlay = (UINT16 *)(mem + CPU_ES_BASE + CPU_BX);
			
			// check exe header
			exe_header_t *header = (exe_header_t *)file_buffer;
			if(header->mz == 0x4d5a || header->mz == 0x5a4d) {
				int header_size = header->header_size * 16;
				int load_size = (header->pages & 0x7ff) * 512 - header_size;
				if(header_size + load_size < 512) {
					load_size = 512 - header_size;
				}
				load_size = min(load_size, file_size - header_size);
				// relocation
				int start_seg = overlay[1];
				for(int i = 0; i < header->relocations; i++) {
					int ofs = *(UINT16 *)(file_buffer + header->relocation_table + i * 4 + 0);
					int seg = *(UINT16 *)(file_buffer + header->relocation_table + i * 4 + 2);
					*(UINT16 *)(file_buffer + header_size + (seg << 4) + ofs) += start_seg;
				}
				memcpy(mem + (overlay[0] << 4), file_buffer + header_size, load_size);
			} else {
				memcpy(mem + (overlay[0] << 4), file_buffer, min(file_size, sizeof(file_buffer)));
			}
		}
		break;
	case 0x04:
		// Load And Execute In Background (European MS-DOS 4.0 only)
//	case 0x05:
//		// DOS 5+ - Set Execution State
	case 0x80:
		// DR DOS v3.41 - Run Already-Loaded Kernel File
	case 0xf0:
	case 0xf1:
		// DIET v1.10+
	case 0xfd:
	case 0xfe:
		// unknown function called in FreeCOM
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_4ch()
{
	msdos_process_terminate(current_psp, CPU_AL, 1);
}

inline void msdos_int_21h_4dh()
{
	CPU_AX = retval;
}

inline void msdos_int_21h_4eh()
{
	process_t *process = msdos_process_info_get(current_psp);
	UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
	find_t *find = (find_t *)(mem + dta_laddr);
	const char *path = msdos_trimmed_path((char *)(mem + CPU_DS_BASE + CPU_DX));
	WIN32_FIND_DATAA fd = {0};
	
	dtainfo_t *dtainfo = msdos_dta_info_get(current_psp, LFN_DTA_LADDR);
	find->find_magic = FIND_MAGIC;
	find->dta_index = dtainfo - dtalist;
	my_strcpy_s(process->volume_label, sizeof(process->volume_label), msdos_volume_label(path));
	dtainfo->allowable_mask = CPU_CL;
	// note: SO1 dir command sets 0x3f, but only directories and volue label are found if bit3 is set :-(
	if((dtainfo->allowable_mask & 0x3f) == 0x3f) {
		dtainfo->allowable_mask &= ~0x08;
	}
	bool label_only = (dtainfo->allowable_mask == 8);
	
	if((dtainfo->allowable_mask & 8) && !msdos_match_volume_label(path, msdos_short_volume_label(process->volume_label))) {
		dtainfo->allowable_mask &= ~8;
	}
	if(!label_only && (dtainfo->find_handle = MyFindFirstFileA(path, &fd)) != INVALID_HANDLE_VALUE) {
		while(!msdos_find_file_check_attribute(fd.dwFileAttributes, dtainfo->allowable_mask, 0) ||
		      !msdos_find_file_has_8dot3name(&fd)) {
			if(!MyFindNextFileA(dtainfo->find_handle, &fd)) {
				FindClose(dtainfo->find_handle);
				dtainfo->find_handle = INVALID_HANDLE_VALUE;
				break;
			}
		}
	}
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		find->attrib = (UINT8)(fd.dwFileAttributes & 0x3f);
		msdos_find_file_conv_local_time(&fd);
		FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->date, &find->time);
		find->size = fd.nFileSizeLow;
		my_strcpy_s(find->name, sizeof(find->name), msdos_short_name(&fd));
		CPU_AX = 0;
	} else if(dtainfo->allowable_mask & 8) {
		find->attrib = 8;
		find->size = 0;
		my_strcpy_s(find->name, sizeof(find->name), msdos_short_volume_label(process->volume_label));
		dtainfo->allowable_mask &= ~8;
		CPU_AX = 0;
	} else {
		DWORD error = GetLastError();
		CPU_AX = (error == ERROR_FILE_NOT_FOUND) ? ERROR_NO_MORE_FILES : msdos_error_code(error);
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_4fh()
{
	process_t *process = msdos_process_info_get(current_psp);
	UINT32 dta_laddr = (process->dta.w.h << 4) + process->dta.w.l;
	find_t *find = (find_t *)(mem + dta_laddr);
	WIN32_FIND_DATAA fd = {0};
	
	if(find->find_magic != FIND_MAGIC || find->dta_index >= MAX_DTAINFO) {
		CPU_AX = 0x12;
		CPU_SET_C_FLAG(1);
		return;
	}
	dtainfo_t *dtainfo = &dtalist[find->dta_index];
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		if(MyFindNextFileA(dtainfo->find_handle, &fd)) {
			while(!msdos_find_file_check_attribute(fd.dwFileAttributes, dtainfo->allowable_mask, 0) ||
			      !msdos_find_file_has_8dot3name(&fd)) {
				if(!MyFindNextFileA(dtainfo->find_handle, &fd)) {
					FindClose(dtainfo->find_handle);
					dtainfo->find_handle = INVALID_HANDLE_VALUE;
					break;
				}
			}
		} else {
			FindClose(dtainfo->find_handle);
			dtainfo->find_handle = INVALID_HANDLE_VALUE;
		}
	}
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		find->attrib = (UINT8)(fd.dwFileAttributes & 0x3f);
		msdos_find_file_conv_local_time(&fd);
		FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->date, &find->time);
		find->size = fd.nFileSizeLow;
		my_strcpy_s(find->name, sizeof(find->name), msdos_short_name(&fd));
		CPU_AX = 0;
	} else if(dtainfo->allowable_mask & 8) {
		find->attrib = 8;
		find->size = 0;
		my_strcpy_s(find->name, sizeof(find->name), msdos_short_volume_label(process->volume_label));
		dtainfo->allowable_mask &= ~8;
		CPU_AX = 0;
	} else {
		CPU_AX = 0x12;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_50h()
{
	if(current_psp != CPU_BX) {
		process_t *process = msdos_process_info_get(current_psp, false);
		if(process != NULL) {
			process->psp = CPU_BX;
		}
		current_psp = CPU_BX;
		msdos_sda_update(current_psp);
	}
}

inline void msdos_int_21h_51h()
{
	process_t *process = msdos_process_info_get(current_psp, false);
	if(process && !title) {
		MySetConsoleTitleA(process->module_path);
	}
	CPU_BX = current_psp;
}

inline void msdos_int_21h_52h()
{
	CPU_LOAD_SREG(CPU_ES_INDEX, DOS_INFO_TOP >> 4);
	CPU_BX = offsetof(dos_info_t, first_dpb);
}

inline void msdos_int_21h_53h()
{
	dpb_t *dpb = (dpb_t *)(mem + CPU_ES_BASE + CPU_BP);
	bpb_t *bpb = (bpb_t *)(mem + CPU_DS_BASE + CPU_SI);
	
	dpb->bytes_per_sector = bpb->bytes_per_sector;
	dpb->highest_sector_num = bpb->sectors_per_track - 1;
	dpb->shift_count = 0;
	dpb->reserved_sectors = 0;
	dpb->fat_num = bpb->fat_num;
	dpb->root_entries = bpb->root_entries;
	dpb->first_data_sector = 0;
	if(bpb->sectors_per_cluster != 0) {
		dpb->highest_cluster_num = (UINT16)(((CPU_CX == 0x4558 && bpb->total_sectors == 0) ? bpb->ext_total_sectors : bpb->total_sectors) / bpb->sectors_per_cluster + 1);
	} else {
		dpb->highest_cluster_num = 0;
	}
	dpb->sectors_per_fat = (CPU_CX == 0x4558 && bpb->sectors_per_fat == 0) ? bpb->ext_sectors_per_fat : bpb->sectors_per_fat;
	dpb->first_dir_sector = 0;
	dpb->device_driver_header = 0;
	dpb->media_type = bpb->media_type;
	dpb->drive_accessed = 0;
	dpb->next_dpb_ofs = 0xffff;
	dpb->next_dpb_seg = 0xffff;
	dpb->first_free_cluster = 0;
	dpb->free_clusters = 0xffff;
}

inline void msdos_int_21h_54h()
{
	process_t *process = msdos_process_info_get(current_psp);
	
	CPU_AL = process->verify;
}

inline void msdos_int_21h_55h()
{
	psp_t *psp = (psp_t *)(mem + (CPU_DX << 4));
	
	memcpy(mem + (CPU_DX << 4), mem + (current_psp << 4), sizeof(psp_t));
	psp->int_22h.dw = *(UINT32 *)(mem + 4 * 0x22);
	psp->int_23h.dw = *(UINT32 *)(mem + 4 * 0x23);
	psp->int_24h.dw = *(UINT32 *)(mem + 4 * 0x24);
	psp->parent_psp = current_psp;
	
	process_t *parent_process = msdos_process_info_get(current_psp);
	process_t *process = msdos_process_info_create(CPU_DX, parent_process->module_path);
	// NOTE: only the first 20 handles are copied to child processes in DOS 3.3-6.0
	if(process->max_files < parent_process->max_files) {
		process->max_files = parent_process->max_files;
	}
	for(int i = 20; i < parent_process->max_files; i++) {
		process->file_table[i - 20] = parent_process->file_table[i - 20];
	}
	current_psp = CPU_DX;
	msdos_sda_update(current_psp);
	
	//increment file ref count
	for(int i = 0; i < process->max_files; i++) {
		int fd = msdos_psp_get_file_table(i, current_psp);
		if(fd < process->max_files) {
			file_handler[fd].valid++;
		}
	}
	
	CPU_AL = 0xf0; // AL is destroyed
}

inline void msdos_int_21h_56h(int lfn)
{
	char src[MAX_PATH], dst[MAX_PATH];
	my_strcpy_s(src, sizeof(src), msdos_trimmed_path((char *)(mem + CPU_DS_BASE + CPU_DX), lfn));
	my_strcpy_s(dst, sizeof(dst), msdos_trimmed_path((char *)(mem + CPU_ES_BASE + CPU_DI), lfn));
	
	if(msdos_is_existing_file(dst) || msdos_is_existing_dir(dst)) {
		CPU_AX = 0x05; // access denied
		CPU_SET_C_FLAG(1);
	} else if(my_rename(src, dst)) {
		CPU_AX = msdos_error_code(_doserrno);
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_57h()
{
	FILETIME time, local;
	FILETIME *ctime, *atime, *mtime;
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	HANDLE hHandle = INVALID_HANDLE_VALUE;
	
	if(!(fd < process->max_files && file_handler[fd].valid && (hHandle = (HANDLE)_get_osfhandle(fd)) != INVALID_HANDLE_VALUE)) {
		CPU_AX = 0x06; // invalid handle
		CPU_SET_C_FLAG(1);
		return;
	}
	ctime = atime = mtime = NULL;
	
	switch(CPU_AL) {
	case 0x00:
	case 0x01:
		mtime = &time;
		break;
//	case 0x02: // DOS 4.x only - Get Extended Attributes For File
//	case 0x03: // DOS 4.x only - Get Extended Attribute Properties
//		break;
	case 0x04:
	case 0x05:
		atime = &time;
		break;
	case 0x06:
	case 0x07:
		ctime = &time;
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		return;
	}
	if(CPU_AL & 1) {
		DosDateTimeToFileTime(CPU_DX, CPU_CX, &local);
		LocalFileTimeToFileTime(&local, &time);
		if(!SetFileTime(hHandle, ctime, atime, mtime)) {
			DWORD err = GetLastError();
			BOOL updated = FALSE;
			if(err == ERROR_ACCESS_DENIED && file_handler[fd].path[0] != '\0' && !(file_handler[fd].info & 0x8000)) {
				HANDLE hTemp = MyCreateFileA(file_handler[fd].path, FILE_WRITE_ATTRIBUTES,
					FILE_SHARE_READ | FILE_SHARE_WRITE | (is_nt_40_or_later ? FILE_SHARE_DELETE : 0),
					NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
				if(hTemp != INVALID_HANDLE_VALUE) {
					if(SetFileTime(hTemp, ctime, atime, mtime)) {
						updated = TRUE;
					} else {
						err = GetLastError();
					}
					CloseHandle(hTemp);
				}
			}
			if(!updated) {
				CPU_AX = msdos_error_code(err);
				CPU_SET_C_FLAG(1);
			}
		}
	} else {
		if(!GetFileTime(hHandle, ctime, atime, mtime)) {
			// assume a device and use the current time
			GetSystemTimeAsFileTime(&time);
		}
		FileTimeToLocalFileTime(&time, &local);
		FileTimeToDosDateTime(&local, &CPU_DX, &CPU_CX);
	}
}

inline void msdos_int_21h_58h()
{
	switch(CPU_AL) {
	case 0x00:
		CPU_AX = malloc_strategy;
		break;
	case 0x01:
//		switch(CPU_BX) {
		switch(CPU_BL) {
		case 0x0000:
		case 0x0001:
		case 0x0002:
		case 0x0040:
		case 0x0041:
		case 0x0042:
		case 0x0080:
		case 0x0081:
		case 0x0082:
			malloc_strategy = CPU_BX;
			msdos_sda_update(current_psp);
			break;
		default:
			unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x02:
		CPU_AL = msdos_mem_get_umb_linked() ? 1 : 0;
		break;
	case 0x03:
//		switch(CPU_BX) {
		switch(CPU_BL) {
		case 0x0000:
			msdos_mem_unlink_umb();
			break;
		case 0x0001:
			msdos_mem_link_umb();
			break;
		default:
			unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_59h()
{
	if(CPU_BX == 0x0000) {
		sda_t *sda = (sda_t *)(mem + SDA_TOP);
		
		CPU_AX = sda->extended_error_code;
		CPU_BH  = sda->error_class;
		CPU_BL  = sda->suggested_action;
		CPU_CH  = sda->locus_of_last_error;
		// XXX: GW-BASIC 3.23 invites the registers contents of CL, DX, SI, DI, DS, and ES are not destroyed
		if(sda->int21h_5d0ah_called != 0) {
			CPU_CL  = sda->int21h_5d0ah_cl;
			CPU_DX = sda->int21h_5d0ah_dx;
//			CPU_SI = sda->int21h_5d0ah_si;
			CPU_DI = sda->last_error_pointer.w.l;
//			CPU_LOAD_SREG(CPU_DS_INDEX, sda->int21h_5d0ah_ds);
			CPU_LOAD_SREG(CPU_ES_INDEX, sda->last_error_pointer.w.h);
		}
		sda->int21h_5d0ah_called = 0;
//	} else if(CPU_BX == 0x0001) {
//		// European MS-DOS 4.0 - Get Hard Error Information
	} else {
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_5ah()
{
	char *path = (char *)(mem + CPU_DS_BASE + CPU_DX);
	int len = (int)strlen(path);
	char tmp[MAX_PATH];
	
	if(MyGetTempFileNameA(path, "TMP", 0, tmp)) {
		int fd = msdos_open(tmp, _O_RDWR | _O_BINARY | _O_CREAT | _O_TRUNC, 0x00);
#ifdef ENABLE_DEBUG_OPEN_FILE
		if(fp_debug_log != NULL) {
			fprintf(fp_debug_log, "int21h_5ah\tfd=%d\trw\t%s\n", fd, tmp);
		}
#endif
		if(fd != -1) {
			MySetFileAttributesA(tmp, msdos_file_attribute_create(CPU_CX) & ~FILE_ATTRIBUTE_READONLY);
			CPU_AX = fd;
			msdos_file_handler_open(fd, tmp, _isatty(fd), 2, msdos_drive_number(tmp), current_psp);
			msdos_psp_set_file_table(fd, fd, current_psp);
			
			strcpy(path, tmp);
			int dx = CPU_DX + len;
			int ds = CPU_DS;
			while(dx > 0xffff) {
				dx -= 0x10;
				ds++;
			}
			CPU_DX = dx;
			CPU_LOAD_SREG(CPU_DS_INDEX, ds);
		} else {
			CPU_AX = msdos_error_code(_doserrno);
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = msdos_error_code(GetLastError());
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_5bh()
{
	const char *path = msdos_local_file_path((char *)(mem + CPU_DS_BASE + CPU_DX), 0);
	
	if(msdos_is_device_path(path) || msdos_is_existing_file(path)) {
		// already exists
#ifdef ENABLE_DEBUG_OPEN_FILE
		if(fp_debug_log != NULL) {
			fprintf(fp_debug_log, "int21h_5bh\tfd=%d\trw\t%s\n", -1, path);
		}
#endif
		CPU_AX = 0x50;
		CPU_SET_C_FLAG(1);
	} else {
		int fd = msdos_fd_limit(msdos_open(path, _O_RDWR | _O_BINARY | _O_CREAT | _O_EXCL, 0x00));
#ifdef ENABLE_DEBUG_OPEN_FILE
		if(fp_debug_log != NULL) {
			fprintf(fp_debug_log, "int21h_5bh\tfd=%d\trw\t%s\n", fd, path);
		}
#endif
		if(fd != -1) {
			MySetFileAttributesA(path, msdos_file_attribute_create(CPU_CX) & ~FILE_ATTRIBUTE_READONLY);
			CPU_AX = fd;
			msdos_file_handler_open(fd, path, _isatty(fd), 2, msdos_drive_number(path), current_psp);
			msdos_psp_set_file_table(fd, fd, current_psp);
		} else {
			CPU_AX = msdos_error_code(_doserrno);
			CPU_SET_C_FLAG(1);
		}
	}
}

inline void msdos_int_21h_5ch()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		if(CPU_AL == 0 || CPU_AL == 1) {
			DWORD offset = ((DWORD)CPU_CX << 16) | (DWORD)CPU_DX;
			DWORD length = ((DWORD)CPU_SI << 16) | (DWORD)CPU_DI;
			if(length == 0) {
				return;
			}
			HANDLE hFile = (HANDLE)_get_osfhandle(fd);
			if(hFile == INVALID_HANDLE_VALUE) {
				CPU_AX = 0x06; // invalid handle
				CPU_SET_C_FLAG(1);
				return;
			}
			BOOL res = FALSE;
			DWORD err = 0;
			
			if(CPU_AL == 0) {
				if(msdos_file_lock_overlapped(fd, offset, length)) {
					CPU_AX = 0x0021; // Lock violation (33)
					CPU_SET_C_FLAG(1);
					return;
				}
				for(int retry = 0; retry <= sharing_retry_count; retry++) {
					if((res = LockFile(hFile, offset, 0, length, 0)) != 0) {
						break;
					}
					err = GetLastError();
					if(err != ERROR_LOCK_VIOLATION && err != ERROR_SHARING_VIOLATION) {
						break;
					}
					if(retry < sharing_retry_count) {
						Sleep((DWORD)sharing_retry_delay * 55);
					}
				}
				if(res) {
					if(!msdos_file_lock_add(fd, current_psp, offset, length)) {
						UnlockFile(hFile, offset, 0, length, 0);
						CPU_AX = 0x0024; // Sharing buffer exceeded (36)
						CPU_SET_C_FLAG(1);
					}
				} else {
					CPU_AX = (err != 0) ? msdos_error_code(err) : 0x0021;
					CPU_SET_C_FLAG(1);
				}
			} else {
				int lock_idx = msdos_file_lock_find(fd, current_psp, offset, length);
				if(lock_idx == -1) {
					CPU_AX = 0x0021; // Lock violation (33)
					CPU_SET_C_FLAG(1);
					return;
				}
				if(UnlockFile(hFile, offset, 0, length, 0)) {
					file_locks[lock_idx].used = false;
				} else {
					err = GetLastError();
					CPU_AX = (err == ERROR_NOT_LOCKED || err == 0) ? 0x0021 : msdos_error_code(err);
					CPU_SET_C_FLAG(1);
				}
			}
			REQUEST_HARDWRE_UPDATE();
		} else {
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_5dh()
{
	switch(CPU_AL) {
	case 0x00: // DOS 3.1+ internal - Server Function Call
		if(*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x12) == 0x0000) {
			// current system
			static bool reenter = false;
			if(!reenter) {
				UINT32 offset = CPU_DS_BASE + CPU_DX;
				CPU_AX = *(UINT16 *)(mem + offset + 0x00);
				CPU_BX = *(UINT16 *)(mem + offset + 0x02);
				CPU_CX = *(UINT16 *)(mem + offset + 0x04);
				CPU_DX = *(UINT16 *)(mem + offset + 0x06);
				CPU_SI = *(UINT16 *)(mem + offset + 0x08);
				CPU_DI = *(UINT16 *)(mem + offset + 0x0a);
				CPU_LOAD_SREG(CPU_DS_INDEX, *(UINT16 *)(mem + offset + 0x0c));
				CPU_LOAD_SREG(CPU_ES_INDEX, *(UINT16 *)(mem + offset + 0x0e));
				reenter = true;
				try {
					msdos_syscall(0x21);
				} catch(...) {
				}
				reenter = false;
			}
		} else {
			CPU_AX = 0x49; //  network software not installed
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01: // DOS 3.1+ internal - Commit All Files For Specified Computer/Process
		if(*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x12) == 0x0000) {
			process_t *process = msdos_process_info_get(current_psp);
			for(int i = 0; i < process->max_files; i++) {
				int fd = msdos_psp_get_file_table(i, current_psp);
				if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
					_commit(fd);
				}
			}
		} else {
			CPU_AX = 0x49; // network software not installed
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x02: // DOS 3.1+ internal - SHARE.EXE - Close File By Name
		{
			UINT32 dpl_addr = CPU_DS_BASE + CPU_DX;
			UINT16 target_si  = *(UINT16 *)(mem + dpl_addr + 0x08); // DPL.SI
			UINT16 target_ds  = *(UINT16 *)(mem + dpl_addr + 0x0c); // DPL.DS
			const char *raw_name = (const char *)(mem + ((UINT32)target_ds << 4) + target_si);
			char target_path[MAX_PATH];
			bool found = false;
			
			if(MyGetFullPathNameA(raw_name, MAX_PATH, target_path, NULL) == 0) {
				my_strcpy_s(target_path, sizeof(target_path), raw_name);
			}
			for(int i = 0; i < MAX_FILES; i++) {
				if(file_handler[i].valid && !file_handler[i].atty && !(file_handler[i].info & 0x8000)) {
					if(_stricmp(file_handler[i].path, target_path) == 0) {
						found = true;
						UINT16 owner_psp = file_handler[i].psp;
						if(!msdos_file_handler_close(i)) {
							_close(i);
						}
						for(int p = 0; p < MAX_PROCESS; p++) {
							if(process_table[p].psp != 0) {
								for(int h = 0; h < process_table[p].max_files; h++) {
									if(msdos_psp_get_file_table(h, process_table[p].psp) == i) {
										msdos_psp_set_file_table(h, 0xff, process_table[p].psp);
									}
								}
							}
						}
						if(owner_psp != 0) {
							for(int h = 0; h < 20; h++) {
								if(msdos_psp_get_file_table(h, owner_psp) == i) {
									msdos_psp_set_file_table(h, 0xff, owner_psp);
								}
							}
						}
					}
				}
			}
			if(found) {
				msdos_stdio_reopen();
			} else {
				CPU_AX = 0x02; // file not found
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x03: // DOS 3.1+ internal - SHARE.EXE - Close All Files For Given Computer
		{
			UINT32 dpl_addr = CPU_DS_BASE + CPU_DX;
			UINT16 computer_id = *(UINT16 *)(mem + dpl_addr + 0x12); // DPL.ID
			
			if(computer_id == 0x0000) {
				for(int i = 0; i < MAX_FILES; i++) {
					if(file_handler[i].valid) {
						UINT16 owner_psp = file_handler[i].psp;
						if(!msdos_file_handler_close(i)) {
							_close(i);
						}
						for(int p = 0; p < MAX_PROCESS; p++) {
							if(process_table[p].psp != 0) {
								for(int h = 0; h < process_table[p].max_files; h++) {
									if(msdos_psp_get_file_table(h, process_table[p].psp) == i) {
										msdos_psp_set_file_table(h, 0xff, process_table[p].psp);
									}
								}
							}
						}
						if(owner_psp != 0) {
							for(int h = 0; h < 20; h++) {
								if(msdos_psp_get_file_table(h, owner_psp) == i) {
									msdos_psp_set_file_table(h, 0xff, owner_psp);
								}
							}
						}
					}
				}
				msdos_stdio_reopen();
			} else {
				CPU_AX = 0x49; // network software not installed
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x04: // DOS 3.1+ internal - SHARE.EXE - Close All Files For Given Process
		{
			UINT32 dpl_addr = CPU_DS_BASE + CPU_DX;
			UINT16 target_psp  = *(UINT16 *)(mem + dpl_addr + 0x10); // DPL.PSP
			UINT16 computer_id = *(UINT16 *)(mem + dpl_addr + 0x12); // DPL.ID
			
			if(computer_id == 0x0000) {
				if(target_psp == 0x0000) {
					target_psp = current_psp;
				}
				for(int i = 0; i < MAX_FILES; i++) {
					if(file_handler[i].valid && file_handler[i].psp == target_psp) {
						if(!msdos_file_handler_close(i)) {
							_close(i);
						}
						msdos_psp_set_file_table(i, 0xff, target_psp);
					}
				}
				if(target_psp == current_psp) {
					msdos_stdio_reopen();
				}
			} else {
				CPU_AX = 0x49; // network software not installed
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x05: // DOS 3.1+ internal - SHARE.EXE - Get Open File List Entry
		{
			UINT32 dpl_addr = CPU_DS_BASE + CPU_DX;
			UINT16 target_index = *(UINT16 *)(mem + dpl_addr + 0x02); // DPL.BX (open file list index)
			UINT16 file_index   = *(UINT16 *)(mem + dpl_addr + 0x04); // DPL.CX (file index within entry)
			int current_index = 0;
			
			for(int fd = 0; fd < max_files; fd++) {
				if(file_handler[fd].valid && !file_handler[fd].atty && !(file_handler[fd].info & 0x8000)) {
					if(current_index == target_index && file_index == 0) {
						sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
						my_strcpy_s((char *)(mem + WORK_TOP), 260, file_handler[fd].path);
						CPU_LOAD_SREG(CPU_ES_INDEX, WORK_TOP >> 4);
						CPU_DI = 0x0000;
						CPU_BX = 0x0000; // machine ID (0 = local)
						CPU_CX = 0x0000;
						for(int i = 0; i < MAX_FILE_LOCKS; i++) {
							if(file_locks[i].used && file_locks[i].fd == fd) {
								CPU_CX++;
							}
						}
						return;
					}
					current_index++;
				}
			}
			CPU_AX = 0x12; // no more files
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x06: // DOS 3.0+ internal - Get Address Of DOS Swappable Data Area
		CPU_LOAD_SREG(CPU_DS_INDEX, SDA_TOP >> 4);
		CPU_SI = offsetof(sda_t, crit_error_flag);
		CPU_CX = 0x80;
		CPU_DX = 0x1a;
		break;
	case 0x07: // DOS 3.1+ network - Get Redirected Printer Mode
	case 0x08: // DOS 3.1+ network - Set Redirected Printer Mode
	case 0x09: // DOS 3.1+ network - Flush Redirected Printer Output
		CPU_AX = 0x49; //  network software not installed
		CPU_SET_C_FLAG(1);
		break;
	case 0x0a: // DOS 3.1+ - Set Extended Error Information
		{
			sda_t *sda = (sda_t *)(mem + SDA_TOP);
			sda->int21h_5d0ah_called    = 1;
			sda->extended_error_code    = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x00); // AX
			// XXX: which one is correct ???
#if 1
			// Ralf Brown's Interrupt List and DR-DOS System and Programmer's Guide
			sda->suggested_action       = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x02); // BL
			sda->error_class            = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x03); // BH
			sda->int21h_5d0ah_cl        = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x04); // CL
			sda->locus_of_last_error    = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x05); // CH
#else
			// PC DOS 7 Technical Update
			sda->error_class            = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x02); // BH
			sda->suggested_action       = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x03); // BL
			sda->locus_of_last_error    = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x04); // CH
			sda->int21h_5d0ah_cl        = *(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x05); // CL
#endif
			sda->int21h_5d0ah_dx        = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x06); // DX
//			sda->int21h_5d0ah_si        = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x08); // SI
			sda->last_error_pointer.w.l = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0a); // DI
//			sda->int21h_5d0ah_ds        = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0c); // DS
			sda->last_error_pointer.w.h = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0e); // ES
		}
		break;
	case 0x0b: // DOS 4.x only - internal - Get DOS Swappable Data Areas
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_5eh()
{
	static char net_machine_name[16] = {0};
	static UINT8 net_machine_name_valid = 0;
	static UINT8 net_machine_name_num = 1;
	
	switch(CPU_AL) {
	case 0x00: // DOS 3.1+ network - Get Machine Name
		{
			char *dest = (char *)(mem + CPU_DS_BASE + CPU_DX);
			char name[256] = {0};
			DWORD dwSize = 256;
			
			if(net_machine_name_valid != 0) {
				memcpy(dest, net_machine_name, 16);
				CPU_CH = net_machine_name_valid;
				CPU_CL = net_machine_name_num;
			} else if(GetComputerNameA(name, &dwSize)) {
				for(int i = 0; i < 15; i++) {
					dest[i] = (i < strlen(name)) ? name[i] : ' ';
				}
				dest[15] = '\0';
				CPU_CH = 0x01; // nonzero valid
				CPU_CL = 0x01; // NetBIOS number for machine name ???
			} else {
				CPU_AX = 0x01;
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x01: // DOS 3.1+ network - Set Machine Name
		{
			const char *src = (const char *)(mem + CPU_DS_BASE + CPU_DX);
			for(int i = 0; i < 15; i++) {
				net_machine_name[i] = (src[i] != '\0') ? src[i] : ' ';
			}
			net_machine_name[15] = '\0';
			net_machine_name_valid = CPU_CH;
			net_machine_name_num = CPU_CL;
		}
		break;
//	case 0x02: // DOS 3.1+ network - Set Network Printer Setup String
//	case 0x03: // DOS 3.1+ network - Get Network Printer Setup String
//	case 0x04: // DOS 3.1+ network - Set Printer Mode
//	case 0x05: // DOS 3.1+ network - Get Printer Mode
	default:
//		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
//		CPU_AX = 0x01;
		CPU_AX = 0x49; //  network software not installed
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_5fh()
{
	switch(CPU_AL) {
	case 0x00: // DOS 3.1+ network - Get Redirection Mode
		if(CPU_BL == 0x04) {
			CPU_BH = 0x01; // disk drive redirection enabled
		} else if(CPU_BL == 0x03) {
			CPU_BH = 0x00; // printer redirection disabled
		} else {
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01: // DOS 3.1+ network - Set Redirection Mode
		if(CPU_BL == 0x04 || CPU_BL == 0x03) {
			// do nothing
		} else {
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x05: // DOS 4.0+ network - Get Extended Redirection List Entry
	case 0x06: // Network - Get Full Redirection List
		CPU_BP = 0;
		for(int i = 0; i < 26; i++) {
			if(msdos_is_remote_drive(i)) {
				CPU_BP++;
			}
		}
	case 0x02: // DOS 3.1+ network - Get Redirection List Entry
		for(int i = 0, index = 0; i < 26; i++) {
			if(msdos_is_remote_drive(i)) {
				if(index == CPU_BX) {
					char volume[] = "A:";
					volume[0] = 'A' + i;
					DWORD dwSize = 128;
					char *local_dst = (char *)(mem + CPU_DS_BASE + CPU_SI);
					char *remote_dst = (char *)(mem + CPU_ES_BASE + CPU_DI);
					
					strcpy(local_dst, volume);
					if(WNetGetConnectionA(volume, remote_dst, &dwSize) != NO_ERROR) {
						remote_dst[0] = '\0';
					}
					if(CPU_AL == 0x06) {
						// "\\SERVER\SHARE\0<password>\0"
						size_t len = strlen(remote_dst);
						remote_dst[len + 1] = '\0'; // terminator of empty password
						CPU_DX = 0x0000;
					}
					cds_t *cds = (cds_t *)(mem + CDS_TOP + sizeof(cds_t) * i);
					CPU_BH = 0x00; // valid
					CPU_BL = 0x04; // disk drive
					CPU_CX = cds->word_3; // stored user parameter from AL=03h
					return;
				}
				index++;
			}
		}
		CPU_AX = 0x12; // no more files
		CPU_SET_C_FLAG(1);
		break;
	case 0x03: // DOS 3.1+ network - Redirect Device
		if(CPU_BL == 0x04) { // disk drive
			NETRESOURCEA nr = {0};
			nr.dwType = RESOURCETYPE_DISK;
			nr.lpLocalName = (LPSTR)(mem + CPU_DS_BASE + CPU_SI);
			nr.lpRemoteName = (LPSTR)(mem + CPU_ES_BASE + CPU_DI);
			DWORD res = WNetAddConnection2A(&nr, NULL, NULL, 0);
			if(res == NO_ERROR) {
				int drv = (nr.lpLocalName[0] & ~0x20) - 'A';
				if(drv >= 0 && drv < 26) {
					msdos_cds_update(drv);
					cds_t *cds = (cds_t *)(mem + CDS_TOP + sizeof(cds_t) * drv);
					cds->word_3 = CPU_CX;
				}
			} else {
				CPU_AX = msdos_error_code(res);
				CPU_SET_C_FLAG(1);
			}
		} else {
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x04: // DOS 3.1+ network - Cancel Redirection
		{
			LPCSTR local_name = (LPCSTR)(mem + CPU_DS_BASE + CPU_SI);
			DWORD res = WNetCancelConnection2A(local_name, 0, FALSE);
			if(res == NO_ERROR) {
				if(local_name[0] != '\0' && local_name[1] == ':') {
					int drv = (local_name[0] & ~0x20) - 'A';
					if(drv >= 0 && drv < 26) {
						msdos_cds_update(drv);
					}
				}
			} else {
				CPU_AX = msdos_error_code(res);
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x07: // DOS 5+ - Enable Drive
		if(msdos_is_valid_drive(CPU_DL)) {
			msdos_cds_update(CPU_DL);
		} else {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x08: // DOS 5+ - Disable Drive
		if(msdos_is_valid_drive(CPU_DL)) {
			cds_t *cds = (cds_t *)(mem + CDS_TOP + sizeof(cds_t) * CPU_DL);
			cds->drive_attrib = 0x0000;
		} else {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		}
		break;
	default:
//		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
//		CPU_AX = 0x01;
		CPU_AX = 0x49; // network software not installed
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_60h(int lfn)
{
	char full[MAX_PATH];
	const char *path = NULL;
	
	if(lfn) {
		char *name;
		*full = '\0';
		MyGetFullPathNameA((char *)(mem + CPU_DS_BASE + CPU_SI), MAX_PATH, full, &name);
		switch(CPU_CL) {
		case 1:
			MyGetShortPathNameA(full, full, MAX_PATH);
			msdos_strupr(full);
			break;
		case 2:
			MyGetLongPathNameA(full, full, MAX_PATH);
			break;
		}
		path = full;
	} else {
		path = msdos_short_full_path((char *)(mem + CPU_DS_BASE + CPU_SI));
	}
	if(*path != '\0') {
		strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), path);
	} else {
		CPU_AX = msdos_error_code(GetLastError());
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_61h()
{
	CPU_AL = 0;
}

inline void msdos_int_21h_62h()
{
	CPU_BX = current_psp;
}

inline void msdos_int_21h_63h()
{
	switch(CPU_AL) {
	case 0x00: // DOS 3.2+ - Get Double Byte Character Set Lead-Byte Table
		CPU_LOAD_SREG(CPU_DS_INDEX, DBCS_TABLE >> 4);
		CPU_SI = (DBCS_TABLE & 0x0f);
		CPU_AL = 0x00;
		break;
	case 0x01: // DOS 2.25, DOS 3.2+ - Set Korean (Hangul) Input Mode
		if(CPU_DL == 0x00 || CPU_DL == 0x01) {
			((psp_t *)(mem + (current_psp << 4)))->interim_console_flag = CPU_DL;
			CPU_AL = 0x00;
		} else {
			CPU_AL = 0xff;
		}
		break;
	case 0x02: // DOS 2.25, DOS 3.2+ - Get Korean (Hangul) Input Mode
		CPU_DL = ((psp_t *)(mem + (current_psp << 4)))->interim_console_flag;
		CPU_AL = 0x00;
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

UINT16 get_extended_country_info(UINT8 func)
{
	switch(func) {
	case 0x01:
		if(CPU_CX >= 5) {
			UINT8 data[1 + 2 + 2 + 2 + sizeof(country_info_t)] = {0};
			DWORD length = min(CPU_CX, sizeof(data));
			CPU_CX = length; // cx = actual transfer size
			data[0] = 0x01;
			*(UINT16 *)(data + 1) = CPU_CX - 3;
			*(UINT16 *)(data + 3) = get_country_info((country_info_t*)(data + 7));
			*(UINT16 *)(data + 5) = active_code_page;
			memcpy(mem + CPU_ES_BASE + CPU_DI, data, length);
//			CPU_AX = active_code_page;
		} else {
			return(0x08); // insufficient memory
		}
		break;
	case 0x02:
		*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + 0) = 0x02;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 1) = (UPPERTABLE_TOP & 0x0f);
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 3) = (UPPERTABLE_TOP >> 4);
//		CPU_AX = active_code_page;
		CPU_CX = 0x05;
		break;
	case 0x03:
		*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + 0) = 0x02;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 1) = (LOWERTABLE_TOP & 0x0f);
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 3) = (LOWERTABLE_TOP >> 4);
//		CPU_AX = active_code_page;
		CPU_CX = 0x05;
		break;
	case 0x04:
		*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + 0) = 0x04;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 1) = (FILENAME_UPPERTABLE_TOP & 0x0f);
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 3) = (FILENAME_UPPERTABLE_TOP >> 4);
//		CPU_AX = active_code_page;
		CPU_CX = 0x05;
		break;
	case 0x05:
		*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + 0) = 0x05;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 1) = (FILENAME_TERMINATOR_TOP & 0x0f);
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 3) = (FILENAME_TERMINATOR_TOP >> 4);
//		CPU_AX = active_code_page;
		CPU_CX = 0x05;
		break;
	case 0x06:
		*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + 0) = 0x06;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 1) = (COLLATING_TABLE_TOP & 0x0f);
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 3) = (COLLATING_TABLE_TOP >> 4);
//		CPU_AX = active_code_page;
		CPU_CX = 0x05;
		break;
	case 0x07:
		*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + 0) = 0x07;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 1) = (DBCS_TOP & 0x0f);
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 3) = (DBCS_TOP >> 4);
//		CPU_AX = active_code_page;
		CPU_CX = 0x05;
		break;
	default:
		return(0x01); // function number invalid
	}
	return(0x00);
}

inline void msdos_int_21h_65h()
{
	switch(CPU_AL) {
	case 0x00:
		if(CPU_CX >= 7) {
			set_country_info((country_info_t *)(mem + CPU_ES_BASE + CPU_DI), CPU_CX - 7);
			CPU_AX = system_code_page;
		} else {
			CPU_AX = 0x0c;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01:
	case 0x02:
	case 0x03:
	case 0x04:
	case 0x05:
	case 0x06:
	case 0x07:
		{
			UINT16 result = get_extended_country_info(CPU_AL);
			if(result) {
				CPU_AX = result;
				CPU_SET_C_FLAG(1);
			} else {
				CPU_AX = active_code_page; // FIXME: is this correct???
			}
		}
		break;
	case 0x20:
	case 0xa0:
		file_buffer[0] = CPU_DL;
		file_buffer[1] = '\0';
		msdos_strupr((char *)file_buffer);
		CPU_DL = file_buffer[0];
		break;
	case 0x21:
	case 0xa1:
		memcpy(file_buffer, mem + CPU_DS_BASE + CPU_DX, CPU_CX);
		file_buffer[CPU_CX] = '\0';
		msdos_strupr((char *)file_buffer);
		memcpy(mem + CPU_DS_BASE + CPU_DX, file_buffer, CPU_CX);
		break;
	case 0x22:
	case 0xa2:
		msdos_strupr((char *)(mem + CPU_DS_BASE + CPU_DX));
		break;
	case 0x23:
	case 0xa3:
		// FIXME: need to check multi-byte (kanji) charactre?
		if(CPU_DL == 'N' || CPU_DL == 'n' || (CPU_DL == 0x82 && CPU_DH == 0x6d) || (CPU_DL == 0x82 && CPU_DH == 0x8e)) {
			// 826dh/828eh: multi-byte (kanji) N and n
			CPU_AX = 0x00;
		} else if(CPU_DL == 'Y' || CPU_DL == 'y' || (CPU_DL == 0x82 && CPU_DH == 0x78) || (CPU_DL == 0x82 && CPU_DH == 0x99)) {
			// 8278h/8299h: multi-byte (kanji) Y and y
			CPU_AX = 0x01;
		} else {
			CPU_AX = 0x02;
		}
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_66h()
{
	switch(CPU_AL) {
	case 0x01:
		CPU_BX = active_code_page;
		CPU_DX = system_code_page;
		break;
	case 0x02:
		if(active_code_page == CPU_BX) {
			CPU_AX = 0xeb41;
		} else if(set_multibyte_code_page(CPU_BX) == 0) {
			active_code_page = CPU_BX;
			msdos_nls_tables_update();
			CPU_AX = 0xeb41;
			set_input_code_page(active_code_page);
			set_output_code_page(active_code_page);
		} else {
			CPU_AX = 0x25;
			CPU_SET_C_FLAG(1);
		}
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_67h()
{
	process_t *process = msdos_process_info_get(current_psp);
	
	if(CPU_BX <= MAX_FILES) {
		int num = max(CPU_BX, 20);
		for(int i = num; i < process->max_files; i++) {
			int fd = msdos_psp_get_file_table(i, current_psp);
			if(fd < process->max_files && file_handler[fd].valid) {
				CPU_AX = 0x04;
				CPU_SET_C_FLAG(1);
				return;
			}
		}
		for(int i = max(process->max_files, 20); i < num; i++) {
			process->file_table[i - 20] = 0xff;
		}
		process->max_files = num;
	} else {
		CPU_AX = 0x08;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_68h()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	if(fd < process->max_files && file_handler[fd].valid) {
		_commit(fd);
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_69h()
{
	drive_info_t *info = (drive_info_t *)(mem + CPU_DS_BASE + CPU_DX);
	char path[] = "A:\\";
	char volume_label[MAX_PATH];
	DWORD serial_number = 0;
	char file_system[MAX_PATH];
	
	if(CPU_BL == 0) {
		path[0] = 'A' + _getdrive() - 1;
	} else {
		path[0] = 'A' + CPU_BL - 1;
	}
	
	switch(CPU_AL) {
	case 0x00:
		if(GetVolumeInformationA(path, volume_label, MAX_PATH, &serial_number, NULL, NULL, file_system, MAX_PATH)) {
			info->info_level = 0;
			info->serial_number = serial_number;
			memset(info->volume_label, 0x20, 11);
			memcpy(info->volume_label, volume_label, min(strlen(volume_label), 11));
			memset(info->file_system, 0x20, 8);
			memcpy(info->file_system, file_system, min(strlen(file_system), 8));
		} else {
			CPU_AX = msdos_error_code(GetLastError());
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01:
		CPU_AX = 0x03;
		CPU_SET_C_FLAG(1);
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_6ah()
{
	CPU_AH = 0x68;
	msdos_int_21h_68h();
}

inline void msdos_int_21h_6bh()
{
	CPU_AL = 0x00;
}

inline void msdos_int_21h_6ch(int lfn)
{
	const char *path = msdos_local_file_path((char *)(mem + CPU_DS_BASE + CPU_SI), lfn);
	int mode = CPU_BL & 0x03;
	
	if(mode < 0x03) {
		if(msdos_is_device_path(path) || msdos_is_existing_file(path)) {
			// file exists
			if(CPU_DL & 1) {
				int fd = -1;
				int sio_port = 0;
				int lpt_port = 0;
				
				if(msdos_is_device_path(path)) {
					fd = msdos_fd_limit(msdos_open_device(path, file_mode[mode].mode, &sio_port, &lpt_port));
				} else {
					fd = msdos_fd_limit(msdos_open(path, file_mode[mode].mode, CPU_BL));
				}
#ifdef ENABLE_DEBUG_OPEN_FILE
				if(fp_debug_log != NULL) {
					fprintf(fp_debug_log, "int21h_6ch\tfd=%d\t%s\t%s\n", fd, file_mode[mode].str, path);
				}
#endif
				if(fd != -1) {
					CPU_AX = fd;
					CPU_CX = 1;
					msdos_file_handler_open(fd, path, _isatty(fd), mode, msdos_device_info(path), current_psp, sio_port, lpt_port);
					sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
					sft->open_mode = CPU_BL;
					if(CPU_BL & 0x80) {
						sft->dev_info |= 0x1000;
					}
					msdos_psp_set_file_table(fd, fd, current_psp);
				} else {
					CPU_AX = msdos_error_code(_doserrno);
					CPU_SET_C_FLAG(1);
				}
			} else if(CPU_DL & 2) {
				int attr = MyGetFileAttributesA(path);
				int fd = -1;
				int sio_port = 0;
				int lpt_port = 0;
				
				if(msdos_is_device_path(path)) {
					fd = msdos_fd_limit(msdos_open_device(path, file_mode[mode].mode, &sio_port, &lpt_port));
				} else {
					fd = msdos_fd_limit(msdos_open(path, _O_RDWR | _O_BINARY | _O_CREAT | _O_TRUNC, CPU_BL));
				}
#ifdef ENABLE_DEBUG_OPEN_FILE
				if(fp_debug_log != NULL) {
					fprintf(fp_debug_log, "int21h_6ch\tfd=%d\t%s\t%s\n", fd, file_mode[mode].str, path);
				}
#endif
				if(fd != -1) {
					if(attr == -1) {
						attr = msdos_file_attribute_create(CPU_CX) & ~FILE_ATTRIBUTE_READONLY;
					}
					MySetFileAttributesA(path, attr);
					CPU_AX = fd;
					CPU_CX = 3;
					msdos_file_handler_open(fd, path, _isatty(fd), 2, msdos_device_info(path), current_psp, sio_port, lpt_port);
					sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
					sft->open_mode = CPU_BL;
					if(CPU_BL & 0x80) {
						sft->dev_info |= 0x1000;
					}
					msdos_psp_set_file_table(fd, fd, current_psp);
				} else {
					CPU_AX = msdos_error_code(_doserrno);
					CPU_SET_C_FLAG(1);
				}
			} else {
#ifdef ENABLE_DEBUG_OPEN_FILE
				if(fp_debug_log != NULL) {
					fprintf(fp_debug_log, "int21h_6ch\tfd=%d\t%s\t%s\n", -1, file_mode[mode].str, path);
				}
#endif
				CPU_AX = 0x50;
				CPU_SET_C_FLAG(1);
			}
		} else {
			// file not exists
			if(CPU_DL & 0x10) {
				int fd = msdos_fd_limit(msdos_open(path, _O_RDWR | _O_BINARY | _O_CREAT | _O_TRUNC, CPU_BL));
#ifdef ENABLE_DEBUG_OPEN_FILE
				if(fp_debug_log != NULL) {
					fprintf(fp_debug_log, "int21h_6ch\tfd=%d\t%s\t%s\n", fd, file_mode[mode].str, path);
				}
#endif
				if(fd != -1) {
					MySetFileAttributesA(path, msdos_file_attribute_create(CPU_CX) & ~FILE_ATTRIBUTE_READONLY);
					CPU_AX = fd;
					CPU_CX = 2;
					msdos_file_handler_open(fd, path, _isatty(fd), 2, msdos_drive_number(path), current_psp);
					sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
					sft->open_mode = CPU_BL;
					if(CPU_BL & 0x80) {
						sft->dev_info |= 0x1000;
					}
					msdos_psp_set_file_table(fd, fd, current_psp);
				} else {
					CPU_AX = msdos_error_code(_doserrno);
					CPU_SET_C_FLAG(1);
				}
			} else {
#ifdef ENABLE_DEBUG_OPEN_FILE
				if(fp_debug_log != NULL) {
					fprintf(fp_debug_log, "int21h_6ch\tfd=%d\t%s\t%s\n", -1, file_mode[mode].str, path);
				}
#endif
				CPU_AX = 0x02;
				CPU_SET_C_FLAG(1);
			}
		}
	} else {
		CPU_AX = 0x0c;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_70h()
{
	switch(CPU_AL) {
	case 0x00: // get ??? info
	case 0x01: // set above info
//		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x7000;
		CPU_SET_C_FLAG(1);
		break;
	case 0x02: // set general internationalization info
		if(CPU_CX >= 7) {
			active_code_page = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 5);
			msdos_nls_tables_update();
			set_country_info((country_info_t *)(mem + CPU_DS_BASE + CPU_SI + 7), CPU_CX - 7);
			CPU_AX = system_code_page;
		} else {
			CPU_AX = 0x0c;
			CPU_SET_C_FLAG(1);
		}
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x7000;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_710dh()
{
	// reset drive
}

inline void msdos_int_21h_7141h()
{
	if(CPU_SI == 0) {
		msdos_int_21h_41h(1);
		return;
	}
	if(CPU_SI != 1) {
		CPU_AX = 5;
		CPU_SET_C_FLAG(1);
	}
	/* wild card and matching attributes... */
	char tmp[MAX_PATH * 2], *tmp_name;
	// copy search pathname (and quick check overrun)
	if(strlen((char *)(mem + CPU_DS_BASE + CPU_DX)) >= MAX_PATH) {
		CPU_AX = 1;
		CPU_SET_C_FLAG(1);
		return;
	}
	my_strcpy_s(tmp, sizeof(tmp), (char *)(mem + CPU_DS_BASE + CPU_DX));
	
	for(char *s = tmp; *s; ++s) {
		if(*s == '/') {
			*s = '\\';
		}
	}
	if((tmp_name = my_strrchr(tmp, '\\')) != NULL) {
		++tmp_name;
	} else {
		tmp_name = my_strchr(tmp, ':');
		tmp_name = tmp_name ? tmp_name + 1 : tmp;
	}
	
	WIN32_FIND_DATAA fd = {0};
	HANDLE fh = MyFindFirstFileA(tmp, &fd);
	if(fh == INVALID_HANDLE_VALUE) {
		CPU_AX = 2;
		CPU_SET_C_FLAG(1);
		return;
	}
	do {
		if(msdos_find_file_check_attribute(fd.dwFileAttributes, CPU_CL, CPU_CH) && msdos_find_file_has_8dot3name(&fd)) {
			my_strcpy_s(tmp_name, sizeof(tmp) - (tmp_name - tmp), fd.cFileName);
			if(my_remove(msdos_trimmed_path(tmp, 1))) {
				CPU_AX = 5;
				CPU_SET_C_FLAG(1);
				break;
			}
		}
	} while(MyFindNextFileA(fh, &fd));
	if(!CPU_C_FLAG) {
		if(GetLastError() != ERROR_NO_MORE_FILES) {
			CPU_SET_C_FLAG(1);
			CPU_AX = 2;
		}
	}
	FindClose(fh);
}

inline void msdos_int_21h_714eh()
{
	process_t *process = msdos_process_info_get(current_psp);
	find_lfn_t *find = (find_lfn_t *)(mem + CPU_ES_BASE + CPU_DI);
	const char *path = (const char *)(mem + CPU_DS_BASE + CPU_DX);
	const char *tmp = "*";
	WIN32_FIND_DATAA fd = {0};
	
	dtainfo_t *dtainfo = msdos_dta_info_get(current_psp, LFN_DTA_LADDR);
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		FindClose(dtainfo->find_handle);
		dtainfo->find_handle = INVALID_HANDLE_VALUE;
	}
	if(strlen(path) == 0) {
		path = tmp;
	}
	my_strcpy_s(process->volume_label, sizeof(process->volume_label), msdos_volume_label(path));
	dtainfo->allowable_mask = CPU_CL;
	dtainfo->required_mask = CPU_CH;
	bool label_only = (dtainfo->allowable_mask == 8);
	
	if((dtainfo->allowable_mask & 8) && !msdos_match_volume_label(path, msdos_short_volume_label(process->volume_label))) {
		dtainfo->allowable_mask &= ~8;
	}
	if(!label_only && (dtainfo->find_handle = MyFindFirstFileA(path, &fd)) != INVALID_HANDLE_VALUE) {
		while(!msdos_find_file_check_attribute(fd.dwFileAttributes, dtainfo->allowable_mask, dtainfo->required_mask)) {
			if(!MyFindNextFileA(dtainfo->find_handle, &fd)) {
				FindClose(dtainfo->find_handle);
				dtainfo->find_handle = INVALID_HANDLE_VALUE;
				break;
			}
		}
	}
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		find->attrib = fd.dwFileAttributes;
		msdos_find_file_conv_local_time(&fd);
		if(CPU_SI == 0) {
			find->ctime_lo.dw = fd.ftCreationTime.dwLowDateTime;
			find->ctime_hi.dw = fd.ftCreationTime.dwHighDateTime;
			find->atime_lo.dw = fd.ftLastAccessTime.dwLowDateTime;
			find->atime_hi.dw = fd.ftLastAccessTime.dwHighDateTime;
			find->mtime_lo.dw = fd.ftLastWriteTime.dwLowDateTime;
			find->mtime_hi.dw = fd.ftLastWriteTime.dwHighDateTime;
		} else {
			FileTimeToDosDateTime(&fd.ftCreationTime, &find->ctime_lo.w.h, &find->ctime_lo.w.l);
			FileTimeToDosDateTime(&fd.ftLastAccessTime, &find->atime_lo.w.h, &find->atime_lo.w.l);
			FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->mtime_lo.w.h, &find->mtime_lo.w.l);
		}
		find->size_hi = fd.nFileSizeHigh;
		find->size_lo = fd.nFileSizeLow;
		my_strcpy_s(find->full_name, sizeof(find->full_name), fd.cFileName);
		my_strcpy_s(find->short_name, sizeof(find->short_name), fd.cAlternateFileName);
		CPU_AX = dtainfo - dtalist + 1;
	} else if(dtainfo->allowable_mask & 8) {
		// volume label
		find->attrib = 8;
		find->size_hi = find->size_lo = 0;
		my_strcpy_s(find->full_name, sizeof(find->full_name), process->volume_label);
		my_strcpy_s(find->short_name, sizeof(find->short_name), msdos_short_volume_label(process->volume_label));
		dtainfo->allowable_mask &= ~8;
		CPU_AX = dtainfo - dtalist + 1;
	} else {
		CPU_AX = msdos_error_code(GetLastError());
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_714fh()
{
	process_t *process = msdos_process_info_get(current_psp);
	find_lfn_t *find = (find_lfn_t *)(mem + CPU_ES_BASE + CPU_DI);
	WIN32_FIND_DATAA fd = {0};
	
	if(CPU_BX - 1u >= MAX_DTAINFO) {
		CPU_AX = 6;
		CPU_SET_C_FLAG(1);
		return;
	}
	dtainfo_t *dtainfo = &dtalist[CPU_BX - 1];
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		if(MyFindNextFileA(dtainfo->find_handle, &fd)) {
			while(!msdos_find_file_check_attribute(fd.dwFileAttributes, dtainfo->allowable_mask, dtainfo->required_mask)) {
				if(!MyFindNextFileA(dtainfo->find_handle, &fd)) {
					FindClose(dtainfo->find_handle);
					dtainfo->find_handle = INVALID_HANDLE_VALUE;
					break;
				}
			}
		} else {
			FindClose(dtainfo->find_handle);
			dtainfo->find_handle = INVALID_HANDLE_VALUE;
		}
	}
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		find->attrib = fd.dwFileAttributes;
		msdos_find_file_conv_local_time(&fd);
		if(CPU_SI == 0) {
			find->ctime_lo.dw = fd.ftCreationTime.dwLowDateTime;
			find->ctime_hi.dw = fd.ftCreationTime.dwHighDateTime;
			find->atime_lo.dw = fd.ftLastAccessTime.dwLowDateTime;
			find->atime_hi.dw = fd.ftLastAccessTime.dwHighDateTime;
			find->mtime_lo.dw = fd.ftLastWriteTime.dwLowDateTime;
			find->mtime_hi.dw = fd.ftLastWriteTime.dwHighDateTime;
		} else {
			FileTimeToDosDateTime(&fd.ftCreationTime, &find->ctime_lo.w.h, &find->ctime_lo.w.l);
			FileTimeToDosDateTime(&fd.ftLastAccessTime, &find->atime_lo.w.h, &find->atime_lo.w.l);
			FileTimeToDosDateTime(&fd.ftLastWriteTime, &find->mtime_lo.w.h, &find->mtime_lo.w.l);
		}
		find->size_hi = fd.nFileSizeHigh;
		find->size_lo = fd.nFileSizeLow;
		my_strcpy_s(find->full_name, sizeof(find->full_name), fd.cFileName);
		my_strcpy_s(find->short_name, sizeof(find->short_name), fd.cAlternateFileName);
	} else if(dtainfo->allowable_mask & 8) {
		// volume label
		find->attrib = 8;
		find->size_hi = find->size_lo = 0;
		my_strcpy_s(find->full_name, sizeof(find->full_name), process->volume_label);
		my_strcpy_s(find->short_name, sizeof(find->short_name), msdos_short_volume_label(process->volume_label));
		dtainfo->allowable_mask &= ~8;
	} else {
		CPU_AX = 0x12;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_71a0h()
{
	const char *path = (const char *)(mem + CPU_DS_BASE + CPU_DX);
	DWORD max_component_len, file_sys_flag;
	
	if(GetVolumeInformationA(MyGetVolumePathNameA(path), NULL, 0, NULL, &max_component_len, &file_sys_flag, CPU_CX == 0 ? NULL : (char *)(mem + CPU_ES_BASE + CPU_DI), CPU_CX)) {
		CPU_AX = 0x0000; // AX is destroyed
		CPU_BX = (UINT16)file_sys_flag & (FILE_CASE_SENSITIVE_SEARCH | FILE_CASE_PRESERVED_NAMES | FILE_UNICODE_ON_DISK | FILE_VOLUME_IS_COMPRESSED);
		CPU_BX |= 0x4000;				// supports LFN functions
		CPU_CX = (UINT16)max_component_len;		// 255
		CPU_DX = (UINT16)max_component_len + 5;	// 260
	} else {
		CPU_AX = msdos_error_code(GetLastError());
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_71a1h()
{
	if(CPU_BX - 1u >= MAX_DTAINFO) {
		CPU_AX = 6;
		CPU_SET_C_FLAG(1);
		return;
	}
	dtainfo_t *dtainfo = &dtalist[CPU_BX - 1];
	if(dtainfo->find_handle != INVALID_HANDLE_VALUE) {
		FindClose(dtainfo->find_handle);
		dtainfo->find_handle = INVALID_HANDLE_VALUE;
	}
}

inline void msdos_int_21h_71a6h()
{
	process_t *process = msdos_process_info_get(current_psp);
	int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
	
	UINT8 *buffer = (UINT8 *)(mem + CPU_DS_BASE + CPU_DX);
#ifdef _MSC_VC6
	struct _stat status;
#else
	struct _stat64 status;
#endif
	DWORD serial_number = 0;
	
	if(fd < process->max_files && file_handler[fd].valid) {
#ifdef _MSC_VC6
		if(_fstat(fd, &status) == 0) {
#else
		if(_fstat64(fd, &status) == 0) {
#endif
			GetVolumeInformationA(MyGetVolumePathNameA(file_handler[fd].path), NULL, 0, &serial_number, NULL, NULL, NULL, 0);
			*(UINT32 *)(buffer + 0x00) = MyGetFileAttributesA(file_handler[fd].path);
			*(UINT32 *)(buffer + 0x04) = (UINT32)(status.st_ctime & 0xffffffff);
			*(UINT32 *)(buffer + 0x08) = (UINT32)((status.st_ctime >> 32) & 0xffffffff);
			*(UINT32 *)(buffer + 0x0c) = (UINT32)(status.st_atime & 0xffffffff);
			*(UINT32 *)(buffer + 0x10) = (UINT32)((status.st_atime >> 32) & 0xffffffff);
			*(UINT32 *)(buffer + 0x14) = (UINT32)(status.st_mtime & 0xffffffff);
			*(UINT32 *)(buffer + 0x18) = (UINT32)((status.st_mtime >> 32) & 0xffffffff);
			*(UINT32 *)(buffer + 0x1c) = serial_number;
			*(UINT32 *)(buffer + 0x20) = (UINT32)((status.st_size >> 32) & 0xffffffff);
			*(UINT32 *)(buffer + 0x24) = (UINT32)(status.st_size & 0xffffffff);
			*(UINT32 *)(buffer + 0x28) = status.st_nlink;
			// this is dummy id and it will be changed when it is reopened...
			*(UINT32 *)(buffer + 0x2c) = 0;
			*(UINT32 *)(buffer + 0x30) = file_handler[fd].id;
		} else {
			CPU_AX = msdos_error_code(_doserrno);
			CPU_SET_C_FLAG(1);
		}
	} else {
		CPU_AX = 0x06;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_71a7h()
{
	switch(CPU_BL) {
	case 0x00:
		if(!FileTimeToDosDateTime((FILETIME *)(mem + CPU_DS_BASE + CPU_SI), &CPU_DX, &CPU_CX)) {
			CPU_AX = msdos_error_code(GetLastError());
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01:
		// NOTE: we need to check BH that shows 10-millisecond untils past time in CX
		if(!DosDateTimeToFileTime(CPU_DX, CPU_CX, (FILETIME *)(mem + CPU_ES_BASE + CPU_DI))) {
			CPU_AX = msdos_error_code(GetLastError());
			CPU_SET_C_FLAG(1);
		}
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x7100;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_71a8h()
{
	if(CPU_DH == 0) {
		char tmp[MAX_PATH], fcb[MAX_PATH];
		my_strcpy_s(tmp, sizeof(tmp), msdos_short_path((char *)(mem + CPU_DS_BASE + CPU_SI)));
		memset(fcb, 0x20, sizeof(fcb));
		int len = (int)strlen(tmp);
		for(int i = 0, pos = 0; i < len; i++) {
			if(tmp[i] == '.') {
				pos = 8;
			} else {
				if(msdos_lead_byte_check(tmp[i])) {
					fcb[pos++] = tmp[i++];
				}
				fcb[pos++] = tmp[i];
			}
		}
		memcpy((char *)(mem + CPU_ES_BASE + CPU_DI), fcb, 11);
	} else {
		strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), msdos_short_path((char *)(mem + CPU_DS_BASE + CPU_SI)));
	}
}

inline void msdos_int_21h_71aah()
{
	char drv[] = "A:", path[MAX_PATH];
	
	if(CPU_BL == 0) {
		drv[0] = 'A' + _getdrive() - 1;
	} else {
		drv[0] = 'A' + CPU_BL - 1;
	}
	switch(CPU_BH) {
	case 0x00:
		if(msdos_is_valid_drive((CPU_BL ? CPU_BL : _getdrive()) - 1)) {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		} else if(DefineDosDeviceA(0, drv, (char *)(mem + CPU_DS_BASE + CPU_DX)) == 0) {
			CPU_AX = 0x03; // path not found
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x01:
		if(!msdos_is_valid_drive((CPU_BL ? CPU_BL : _getdrive()) - 1)) {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		} else if(DefineDosDeviceA(DDD_REMOVE_DEFINITION, drv, NULL) == 0) {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x02:
		if(!msdos_is_valid_drive((CPU_BL ? CPU_BL : _getdrive()) - 1)) {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		} else if(QueryDosDeviceA(drv, path, MAX_PATH) == 0) {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		} else if(strncmp(path, "\\??\\", 4) != 0) {
			CPU_AX = 0x0f; // invalid drive
			CPU_SET_C_FLAG(1);
		} else {
			strcpy((char *)(mem + CPU_DS_BASE + CPU_DX), path + 4);
		}
		break;
	default:
		unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x7100;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_21h_7300h()
{
	CPU_AL = CPU_CL;
	CPU_AH = 0;
}

inline void msdos_int_21h_7302h()
{
	int drive_num = (CPU_DL == 0) ? (_getdrive() - 1) : (CPU_DL - 1);
	UINT16 seg, ofs;
	
	if(CPU_CX < 0x3f) {
		CPU_AL = 0x18;
		CPU_SET_C_FLAG(1);
	} else if(!msdos_drive_param_block_update(drive_num, &seg, &ofs, 1)) {
		CPU_AL = 0xff;
		CPU_SET_C_FLAG(1);
	} else {
		memcpy(mem + CPU_ES_BASE + CPU_DI + 2, mem + (seg << 4) + ofs, sizeof(dpb_t));
	}
}

inline void msdos_int_21h_7303h()
{
	const char *path = (const char *)(mem + CPU_DS_BASE + CPU_DX);
	ext_space_info_t *info = (ext_space_info_t *)(mem + CPU_ES_BASE + CPU_DI);
	DWORD sectors_per_cluster, bytes_per_sector, free_clusters, total_clusters;
	
	if(GetDiskFreeSpaceA(MyGetVolumePathNameA(path), &sectors_per_cluster, &bytes_per_sector, &free_clusters, &total_clusters)) {
		info->size_of_structure = sizeof(ext_space_info_t);
		info->structure_version = 0;
		info->sectors_per_cluster = sectors_per_cluster;
		info->bytes_per_sector = bytes_per_sector;
		info->available_clusters_on_drive = free_clusters;
		info->total_clusters_on_drive = total_clusters;
		info->available_sectors_on_drive = sectors_per_cluster * free_clusters;
		info->total_sectors_on_drive = sectors_per_cluster * total_clusters;
		info->available_allocation_units = free_clusters;	// ???
		info->total_allocation_units = total_clusters;		// ???
	} else {
		CPU_AX = msdos_error_code(GetLastError());
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_21h_dbh()
{
	// Novell NetWare - Workstation - Get Number of Local Drives
	dos_info_t *dos_info = (dos_info_t *)(mem + DOS_INFO_TOP);
	CPU_AL = dos_info->last_drive;
}

inline void msdos_int_21h_dch()
{
	// Novell NetWare - Connection Services - Get Connection Number
	CPU_AL = 0x00;
}

inline void msdos_int_24h()
{
	USHORT lang = get_message_lang();
	const char *message = msdos_critical_error_message(CPU_DI & 0xff);
	int key = 0;
	
	*(UINT8 *)(mem + WORK_TOP) = (UINT8)strlen(message);
	strcpy((char *)(mem + WORK_TOP + 1), message);
	CPU_LOAD_SREG(CPU_ES_INDEX, WORK_TOP >> 4);
	CPU_DI = 0x0000;
	fprintf(stderr, "\n%s", message);
	
	if(!(CPU_AH & 0x80)) {
		if(CPU_AH & 0x01) {
			if(lang == LANG_FRENCH) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_french, 'A' + CPU_AL);
			} else if(lang == LANG_GERMAN) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_german, 'A' + CPU_AL);
			} else if(lang == LANG_ITALIAN) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_italian, 'A' + CPU_AL);
			} else if(lang == LANG_DUTCH) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_dutch, 'A' + CPU_AL);
			} else if(lang == LANG_DANISH) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_danish, 'A' + CPU_AL);
			} else if(lang == LANG_SWEDISH) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_swedish, 'A' + CPU_AL);
			} else if(lang == LANG_FINNISH) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_finnish, 'A' + CPU_AL);
			} else if(lang == LANG_RUSSIAN) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_russian, 'A' + CPU_AL);
			} else if(lang == LANG_SPANISH) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_spanish, 'A' + CPU_AL);
			} else if(lang == LANG_PORTUGUESE) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_portuguese, 'A' + CPU_AL);
			} else if(lang == LANG_BRAZILIAN) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_brazilian, 'A' + CPU_AL);
			} else if(lang == LANG_JAPANESE) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_japanese, 'A' + CPU_AL);
			} else if(lang == LANG_KOREAN) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_korean, 'A' + CPU_AL);
			} else if(lang == LANG_CHINESE) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_chinese, 'A' + CPU_AL);
			} else if(lang == LANG_TAIWANESE) {
				fprintf(stderr, " %s %c", (const char*)writing_drive_taiwanese, 'A' + CPU_AL);
			} else if(lang == LANG_TAIWANESE_IBM5550) {
				fprintf(stderr, " %s %c", taiwanese_from_big5_to_ibm5550((const char*)writing_drive_taiwanese), 'A' + CPU_AL);
			} else {
				fprintf(stderr, " %s %c", "writing drive", 'A' + CPU_AL);
			}
		} else {
			if(lang == LANG_FRENCH) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_french, 'A' + CPU_AL);
			} else if(lang == LANG_GERMAN) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_german, 'A' + CPU_AL);
			} else if(lang == LANG_ITALIAN) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_italian, 'A' + CPU_AL);
			} else if(lang == LANG_DUTCH) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_dutch, 'A' + CPU_AL);
			} else if(lang == LANG_DANISH) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_danish, 'A' + CPU_AL);
			} else if(lang == LANG_SWEDISH) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_swedish, 'A' + CPU_AL);
			} else if(lang == LANG_FINNISH) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_finnish, 'A' + CPU_AL);
			} else if(lang == LANG_RUSSIAN) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_russian, 'A' + CPU_AL);
			} else if(lang == LANG_SPANISH) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_spanish, 'A' + CPU_AL);
			} else if(lang == LANG_PORTUGUESE) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_portuguese, 'A' + CPU_AL);
			} else if(lang == LANG_BRAZILIAN) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_brazilian, 'A' + CPU_AL);
			} else if(lang == LANG_JAPANESE) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_japanese, 'A' + CPU_AL);
			} else if(lang == LANG_KOREAN) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_korean, 'A' + CPU_AL);
			} else if(lang == LANG_CHINESE) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_chinese, 'A' + CPU_AL);
			} else if(lang == LANG_TAIWANESE) {
				fprintf(stderr, " %s %c", (const char*)reading_drive_taiwanese, 'A' + CPU_AL);
			} else if(lang == LANG_TAIWANESE_IBM5550) {
				fprintf(stderr, " %s %c", taiwanese_from_big5_to_ibm5550((const char*)reading_drive_taiwanese), 'A' + CPU_AL);
			} else {
				fprintf(stderr, " %s %c", "reading drive", 'A' + CPU_AL);
			}
		}
	}
	fprintf(stderr, "\n");
	
	{
		if(lang == LANG_FRENCH) {
			fprintf(stderr, "%s", (const char*)abort_french);
		} else if(lang == LANG_GERMAN) {
			fprintf(stderr, "%s", (const char*)abort_german);
		} else if(lang == LANG_ITALIAN) {
			fprintf(stderr, "%s", (const char*)abort_italian);
		} else if(lang == LANG_DUTCH) {
			fprintf(stderr, "%s", (const char*)abort_dutch);
		} else if(lang == LANG_DANISH) {
			fprintf(stderr, "%s", (const char*)abort_danish);
		} else if(lang == LANG_SWEDISH) {
			fprintf(stderr, "%s", (const char*)abort_swedish);
		} else if(lang == LANG_FINNISH) {
			fprintf(stderr, "%s", (const char*)abort_finnish);
		} else if(lang == LANG_RUSSIAN) {
			fprintf(stderr, "%s", (const char*)abort_russian);
		} else if(lang == LANG_SPANISH) {
			fprintf(stderr, "%s", (const char*)abort_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			fprintf(stderr, "%s", (const char*)abort_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			fprintf(stderr, "%s", (const char*)abort_brazilian);
		} else if(lang == LANG_JAPANESE) {
			fprintf(stderr, "%s", (const char*)abort_japanese);
		} else if(lang == LANG_KOREAN) {
			fprintf(stderr, "%s", (const char*)abort_korean);
		} else if(lang == LANG_CHINESE) {
			fprintf(stderr, "%s", (const char*)abort_chinese);
		} else if(lang == LANG_TAIWANESE) {
			fprintf(stderr, "%s", (const char*)abort_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			fprintf(stderr, "%s", taiwanese_from_big5_to_ibm5550((const char*)abort_taiwanese));
		} else {
			fprintf(stderr, "%s", "Abort");
		}
	}
	if(CPU_AH & 0x10) {
		if(lang == LANG_FRENCH) {
			fprintf(stderr, ", %s", (const char*)retry_french);
		} else if(lang == LANG_GERMAN) {
			fprintf(stderr, ", %s", (const char*)retry_german);
		} else if(lang == LANG_ITALIAN) {
			fprintf(stderr, ", %s", (const char*)retry_italian);
		} else if(lang == LANG_DUTCH) {
			fprintf(stderr, ", %s", (const char*)retry_dutch);
		} else if(lang == LANG_DANISH) {
			fprintf(stderr, ", %s", (const char*)retry_danish);
		} else if(lang == LANG_SWEDISH) {
			fprintf(stderr, ", %s", (const char*)retry_swedish);
		} else if(lang == LANG_FINNISH) {
			fprintf(stderr, ", %s", (const char*)retry_finnish);
		} else if(lang == LANG_RUSSIAN) {
			fprintf(stderr, ", %s", (const char*)retry_russian);
		} else if(lang == LANG_SPANISH) {
			fprintf(stderr, ", %s", (const char*)retry_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			fprintf(stderr, ", %s", (const char*)retry_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			fprintf(stderr, ", %s", (const char*)retry_brazilian);
		} else if(lang == LANG_JAPANESE) {
			fprintf(stderr, ", %s", (const char*)retry_japanese);
		} else if(lang == LANG_KOREAN) {
			fprintf(stderr, ", %s", (const char*)retry_korean);
		} else if(lang == LANG_CHINESE) {
			fprintf(stderr, ", %s", (const char*)retry_chinese);
		} else if(lang == LANG_TAIWANESE) {
			fprintf(stderr, ", %s", (const char*)retry_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			fprintf(stderr, ", %s", taiwanese_from_big5_to_ibm5550((const char*)retry_taiwanese));
		} else {
			fprintf(stderr, ", %s", "Retry");
		}
	}
	if(CPU_AH & 0x20) {
		if(lang == LANG_FRENCH) {
			fprintf(stderr, ", %s", (const char*)ignore_french);
		} else if(lang == LANG_GERMAN) {
			fprintf(stderr, ", %s", (const char*)ignore_german);
		} else if(lang == LANG_ITALIAN) {
			fprintf(stderr, ", %s", (const char*)ignore_italian);
		} else if(lang == LANG_DUTCH) {
			fprintf(stderr, ", %s", (const char*)ignore_dutch);
		} else if(lang == LANG_DANISH) {
			fprintf(stderr, ", %s", (const char*)ignore_danish);
		} else if(lang == LANG_SWEDISH) {
			fprintf(stderr, ", %s", (const char*)ignore_swedish);
		} else if(lang == LANG_FINNISH) {
			fprintf(stderr, ", %s", (const char*)ignore_finnish);
		} else if(lang == LANG_RUSSIAN) {
			fprintf(stderr, ", %s", (const char*)ignore_russian);
		} else if(lang == LANG_SPANISH) {
			fprintf(stderr, ", %s", (const char*)ignore_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			fprintf(stderr, ", %s", (const char*)ignore_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			fprintf(stderr, ", %s", (const char*)ignore_brazilian);
		} else if(lang == LANG_JAPANESE) {
			fprintf(stderr, ", %s", (const char*)ignore_japanese);
		} else if(lang == LANG_KOREAN) {
			fprintf(stderr, ", %s", (const char*)ignore_korean);
		} else if(lang == LANG_CHINESE) {
			fprintf(stderr, ", %s", (const char*)ignore_chinese);
		} else if(lang == LANG_TAIWANESE) {
			fprintf(stderr, ", %s", (const char*)ignore_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			fprintf(stderr, ", %s", taiwanese_from_big5_to_ibm5550((const char*)ignore_taiwanese));
		} else {
			fprintf(stderr, ", %s", "Ignore");
		}
	}
	if(CPU_AH & 0x08) {
		if(lang == LANG_FRENCH) {
			fprintf(stderr, ", %s", (const char*)fail_french);
		} else if(lang == LANG_GERMAN) {
			fprintf(stderr, ", %s", (const char*)fail_german);
		} else if(lang == LANG_ITALIAN) {
			fprintf(stderr, ", %s", (const char*)fail_italian);
		} else if(lang == LANG_DUTCH) {
			fprintf(stderr, ", %s", (const char*)fail_dutch);
		} else if(lang == LANG_DANISH) {
			fprintf(stderr, ", %s", (const char*)fail_danish);
		} else if(lang == LANG_SWEDISH) {
			fprintf(stderr, ", %s", (const char*)fail_swedish);
		} else if(lang == LANG_FINNISH) {
			fprintf(stderr, ", %s", (const char*)fail_finnish);
		} else if(lang == LANG_RUSSIAN) {
			fprintf(stderr, ", %s", (const char*)fail_russian);
		} else if(lang == LANG_SPANISH) {
			fprintf(stderr, ", %s", (const char*)fail_spanish);
		} else if(lang == LANG_PORTUGUESE) {
			fprintf(stderr, ", %s", (const char*)fail_portuguese);
		} else if(lang == LANG_BRAZILIAN) {
			fprintf(stderr, ", %s", (const char*)fail_brazilian);
		} else if(lang == LANG_JAPANESE) {
			fprintf(stderr, ", %s", (const char*)fail_japanese);
		} else if(lang == LANG_KOREAN) {
			fprintf(stderr, ", %s", (const char*)fail_korean);
		} else if(lang == LANG_CHINESE) {
			fprintf(stderr, ", %s", (const char*)fail_chinese);
		} else if(lang == LANG_TAIWANESE) {
			fprintf(stderr, ", %s", (const char*)fail_taiwanese);
		} else if(lang == LANG_TAIWANESE_IBM5550) {
			fprintf(stderr, ", %s", taiwanese_from_big5_to_ibm5550((const char*)fail_taiwanese));
		} else {
			fprintf(stderr, ", %s", "Fail");
		}
	}
	fprintf(stderr, "? ");
	
	while(1) {
		while(!_kbhit()) {
			Sleep(10);
		}
		key = _getch();
		
		if(key == 0x00 || key == 0xe0) {
			int res = _getch();
		} else if(key == 'I' || key == 'i') {
			if(CPU_AH & 0x20) {
				CPU_AL = 0;
				break;
			}
		} else if(key == 'R' || key == 'r') {
			if(CPU_AH & 0x10) {
				CPU_AL = 1;
				break;
			}
		} else if(key == 'A' || key == 'a') {
			CPU_AL = 2;
			break;
		} else if(key == 'F' || key == 'f') {
			if(CPU_AH & 0x08) {
				CPU_AL = 3;
				break;
			}
		}
	}
	fprintf(stderr, "%c\n", key);
	
	// clear indos flag
	((sda_t *)(mem + SDA_TOP))->indos_flag = 0;
}

inline void msdos_int_25h()
{
	UINT16 seg, ofs;
	DWORD dwSize;
	
	CPU_PUSHF();
	
	if(!(CPU_AL < 26)) {
		CPU_AL = 0x01; // unit unknown
		CPU_SET_C_FLAG(1);
	} else if(!msdos_drive_param_block_update(CPU_AL, &seg, &ofs, 0)) {
		CPU_AL = 0x02; // drive not ready
		CPU_SET_C_FLAG(1);
	} else {
		dpb_t *dpb = (dpb_t *)(mem + (seg << 4) + ofs);
		char dev[64];
		my_snprintf(dev, sizeof(dev), "\\\\.\\%c:", 'A' + CPU_AL);
		
		HANDLE hFile = CreateFileA(dev, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, NULL);
		if(hFile == INVALID_HANDLE_VALUE) {
			CPU_AL = 0x02; // drive not ready
			CPU_SET_C_FLAG(1);
		} else {
			UINT32 top_sector  = CPU_DX;
			UINT16 sector_num  = CPU_CX;
			UINT32 buffer_addr = CPU_DS_BASE + CPU_BX;
			
			if(sector_num == 0xffff) {
				top_sector = *(UINT32 *)(mem + buffer_addr + 0);
				sector_num = *(UINT16 *)(mem + buffer_addr + 4);
				UINT16 tmp_ofs = *(UINT16 *)(mem + buffer_addr + 6);
				UINT16 tmp_seg = *(UINT16 *)(mem + buffer_addr + 8);
				buffer_addr = (tmp_seg << 4) + tmp_ofs;
			}
//			if(DeviceIoControl(hFile, FSCTL_LOCK_VOLUME, NULL, 0, NULL, 0, &dwSize, NULL) == 0) {
//				CPU_AL = 0x02; // drive not ready
//				CPU_SET_C_FLAG(1);
//			} else 
			if(SetFilePointer(hFile, top_sector * dpb->bytes_per_sector, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
				CPU_AL = 0x08; // sector not found
				CPU_SET_C_FLAG(1);
			} else if(ReadFile(hFile, mem + buffer_addr, sector_num * dpb->bytes_per_sector, &dwSize, NULL) == 0) {
				CPU_AL = 0x0b; // read error
				CPU_SET_C_FLAG(1);
			}
			CloseHandle(hFile);
		}
	}
}

inline void msdos_int_26h()
{
	// this operation may cause serious damage for drives, so support only floppy disk...
	UINT16 seg, ofs;
	DWORD dwSize;
	
	CPU_PUSHF();
	
	if(!(CPU_AL < 26)) {
		CPU_AL = 0x01; // unit unknown
		CPU_SET_C_FLAG(1);
	} else if(!msdos_drive_param_block_update(CPU_AL, &seg, &ofs, 0)) {
		CPU_AL = 0x02; // drive not ready
		CPU_SET_C_FLAG(1);
	} else {
		dpb_t *dpb = (dpb_t *)(mem + (seg << 4) + ofs);
		char dev[64];
		my_snprintf(dev, sizeof(dev), "\\\\.\\%c:", 'A' + CPU_AL);
		
		if(dpb->media_type == 0xf8) {
			// this drive is not a floppy
//			if(!(((dos_info_t *)(mem + DOS_INFO_TOP))->dos_flag & 0x40)) {
//				fatalerror("This application tried the absolute disk write to drive %c:\n", 'A' + CPU_AL);
//			}
			CPU_AL = 0x02; // drive not ready
			CPU_SET_C_FLAG(1);
		} else {
			HANDLE hFile = CreateFileA(dev, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_NO_BUFFERING, NULL);
			if(hFile == INVALID_HANDLE_VALUE) {
				CPU_AL = 0x02; // drive not ready
				CPU_SET_C_FLAG(1);
			} else {
				UINT32 top_sector  = CPU_DX;
				UINT16 sector_num  = CPU_CX;
				UINT32 buffer_addr = CPU_DS_BASE + CPU_BX;
				
				if(sector_num == 0xffff) {
					top_sector = *(UINT32 *)(mem + buffer_addr + 0);
					sector_num = *(UINT16 *)(mem + buffer_addr + 4);
					UINT16 tmp_ofs = *(UINT16 *)(mem + buffer_addr + 6);
					UINT16 tmp_seg = *(UINT16 *)(mem + buffer_addr + 8);
					buffer_addr = (tmp_seg << 4) + tmp_ofs;
				}
				if(DeviceIoControl(hFile, FSCTL_LOCK_VOLUME, NULL, 0, NULL, 0, &dwSize, NULL) == 0) {
					CPU_AL = 0x02; // drive not ready
					CPU_SET_C_FLAG(1);
				} else if(SetFilePointer(hFile, top_sector * dpb->bytes_per_sector, NULL, FILE_BEGIN) == INVALID_SET_FILE_POINTER && GetLastError() != NO_ERROR) {
					CPU_AL = 0x08; // sector not found
					CPU_SET_C_FLAG(1);
				} else if(WriteFile(hFile, mem + buffer_addr, sector_num * dpb->bytes_per_sector, &dwSize, NULL) == 0) {
					CPU_AL = 0x0a; // write error
					CPU_SET_C_FLAG(1);
				}
				CloseHandle(hFile);
			}
		}
	}
}

inline void msdos_int_27h()
{
	int paragraphs = (min(CPU_DX, 0xfff0) + 15) >> 4;
	try {
		msdos_mem_realloc(CPU_CS, paragraphs, NULL);
	} catch(...) {
		// recover the broken MCB
		msdos_mem_recover_mcb(CPU_CS - 1);
		msdos_mem_realloc(CPU_CS, paragraphs, NULL);
	}
	msdos_process_terminate(CPU_CS, retval | 0x300, 0);
}

inline void msdos_int_29h()
{
	if(src_int_num != 0) {
		unsigned int int_num = src_int_num;
		src_int_num = 0;
		msdos_putch_fast(CPU_AL, int_num, CPU_AH);
	} else {
		msdos_putch_fast(CPU_AL, 0x29, CPU_AH);
	}
}

inline void msdos_int_2eh()
{
	char tmp[MAX_PATH], command[MAX_PATH], opt[MAX_PATH];
	memset(tmp, 0, sizeof(tmp));
	my_strcpy_s(tmp, sizeof(tmp), (char *)(mem + CPU_DS_BASE + CPU_SI));
	char *token = my_strtok(tmp, " ");
	my_strcpy_s(command, sizeof(command), token);
	my_strcpy_s(opt, sizeof(opt), token + strlen(token) + 1);
	
	param_block_t *param = (param_block_t *)(mem + WORK_TOP);
	param->env_seg = 0;
	param->cmd_line.w.l = 56;
	param->cmd_line.w.h = (WORK_TOP >> 4);
	param->fcb1.w.l = 24;
	param->fcb1.w.h = (WORK_TOP >> 4);
	param->fcb2.w.l = 40;
	param->fcb2.w.h = (WORK_TOP >> 4);
	
	char argv[2][MAX_PATH];
	int argc = 0;
	my_strcpy_s(tmp, sizeof(tmp), opt);
	token = my_strtok(tmp, " ");
	for(; token && argc < 2;) {
		if(strlen(token) != 0) {
			my_strcpy_s(argv[argc++], sizeof(argv[0]), token);
		}
		token = my_strtok(NULL, " ");
	}
	for(int i = 0, tmp_ofs = 24; i < 2; i++, tmp_ofs += 16) {
		fcb_t *fcb = (fcb_t *)(mem + WORK_TOP + tmp_ofs);
		if(i < argc) {
			msdos_init_fcb_in_psp(fcb, argv[i]);
		} else {
			msdos_init_fcb_in_psp(fcb, NULL);
		}
	}
	
	cmd_line_t *cmd_line = (cmd_line_t *)(mem + WORK_TOP + 56);
	cmd_line->len = (UINT8)strlen(opt);
	my_strcpy_s(cmd_line->cmd, sizeof(cmd_line->cmd), opt);
	cmd_line->cmd[cmd_line->len] = 0x0d;
	
	try {
		if(msdos_process_exec(command, param, 0)) {
			CPU_AX = 0xffff; // error before processing command
		} else {
			// set flag to set retval to ax when the started process is terminated
			process_t *process = msdos_process_info_get(current_psp);
			process->called_by_int2eh = true;
		}
	} catch(...) {
		CPU_AX = 0xffff; // error before processing command
	}
}

inline void msdos_int_2fh_05h()
{
	USHORT lang = get_message_lang();
	const char *message = NULL;
#if 0
	if(((psp_t *)(mem + (current_psp << 4)))->dos_major_version < 4 && CPU_AL != 0) {
		message = msdos_standard_error_message(CPU_AL);
		strcpy((char *)(mem + WORK_TOP), message);
		CPU_LOAD_SREG(CPU_ES_INDEX, WORK_TOP >> 4);
		CPU_DI = 0x0000;
		CPU_AL = 0x01;
		return;
	}
#endif
	switch(CPU_AL) {
	case 0x00:
		// critical error handler is installed
		CPU_AL = 0xff;
		break;
	case 0x01:
		message = msdos_standard_error_message(CPU_BX);
		strcpy((char *)(mem + WORK_TOP), message);
		CPU_LOAD_SREG(CPU_ES_INDEX, WORK_TOP >> 4);
		CPU_DI = 0x0000;
		CPU_AL = 0x01;
		CPU_SET_C_FLAG(0);
		break;
	case 0x02:
//		message = msdos_param_error_message(CPU_BX);
		message = msdos_standard_error_message(CPU_BX);
		strcpy((char *)(mem + WORK_TOP), message);
		CPU_LOAD_SREG(CPU_ES_INDEX, WORK_TOP >> 4);
		CPU_DI = 0x0000;
		CPU_AL = 0x01;
		CPU_SET_C_FLAG(0);
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
	}
}

inline void msdos_int_2fh_06h()
{
	switch(CPU_AL) {
	case 0x00:
		// ASSIGN is not installed
//		CPU_AL = 0x00;
		break;
	case 0x01:
		// this call is available from within MIRROR.COM even if ASSIGN is not installed
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	}
}

inline void msdos_int_2fh_10h()
{
	switch(CPU_AL) {
	case 0x00:
		// SHARE is installed
		CPU_AL = 0xff;
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

#ifdef SUPPORT_MSCDEX
inline void msdos_int_2fh_11h()
{
	switch(CPU_AL) {
	case 0x00:
		if(CPU_READ_STACK() == 0xdada) {
			// MSCDEX is installed
			CPU_AL = 0xff;
			CPU_WRITE_STACK(0xadad);
		} else {
			// Network Redirector is not installed
//			CPU_AL = 0x00;
		}
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}
#endif

inline void msdos_int_2fh_12h()
{
	switch(CPU_AL) {
	case 0x00: // DOS 3.0+ internal functions are installed
		CPU_AL = 0xff;
		break;
	case 0x01: // DOS 3.0+ internal - Close Current File
		{
			UINT32 sft_addr = CPU_ES_BASE + CPU_DI;
			UINT32 sft_base = SFT_TOP + 6;
			if(sft_addr >= sft_base && (sft_addr - sft_base) % sizeof(sft_t) == 0) {
				int fd = (sft_addr - sft_base) / sizeof(sft_t);
				if(fd >= 0 && fd < max_files && file_handler[fd].valid) {
					if(!msdos_file_handler_close(fd)) {
						_close(fd);
					}
					CPU_SET_C_FLAG(0);
					break;
				}
			}
			CPU_AX = 0x06; // invalid handle
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x02: // DOS 3.0+ internal - Get Interrupt Address
		{
			UINT16 stack = CPU_READ_STACK();
			CPU_BX = *(UINT16 *)(mem + 4 * stack + 0);
			CPU_LOAD_SREG(CPU_ES_INDEX, *(UINT16 *)(mem + 4 * stack + 2));
		}
		break;
	case 0x03: // DOS 3.0+ Internal - Get DOS Data Segment
		CPU_LOAD_SREG(CPU_DS_INDEX, DEVICE_TOP >> 4);
		break;
	case 0x04: // DOS 3.0+ internal - Normalize Path Separator
		{
			UINT16 stack = CPU_READ_STACK();
			CPU_AL = (stack == '/') ? '\\' : stack;
			CPU_SET_Z_FLAG(CPU_AL == '\\');
		}
		break;
	case 0x05: // DOS 3.0+ internal - Output Character To Standard Output
		{
			UINT16 c = CPU_READ_STACK();
			if((c >> 0) & 0xff) {
				msdos_putch((c >> 0) & 0xff, 0x2f, 0x12);
			}
			if((c >> 8) & 0xff) {
				msdos_putch((c >> 8) & 0xff, 0x2f, 0x12);
			}
		}
		break;
//	case 0x06: // DOS 3.0+ internal - Invoke Critical Error
//	case 0x07: // DOS 3.0+ internal - Make Disk Buffer Most Recentry Used
	case 0x08: // DOS 3.0+ internal - Decrement SFT Reference Count
		{
			sft_t *sft = (sft_t *)(mem + CPU_ES_BASE + CPU_DI);
			CPU_AX = sft->ref_count;
			if(sft->ref_count > 0) {
				sft->ref_count--;
			}
			UINT32 sft_addr = CPU_ES_BASE + CPU_DI;
			UINT32 sft_base = SFT_TOP + 6;
			if(sft_addr >= sft_base && (sft_addr - sft_base) % sizeof(sft_t) == 0) {
				int fd = (sft_addr - sft_base) / sizeof(sft_t);
				if(fd >= 0 && fd < max_files && file_handler[fd].valid > 0) {
					file_handler[fd].valid--;
				}
			}
		}
		break;
//	case 0x09: // DOS 3.0+ internal - Flush and Free Disk Buffer
//	case 0x0a: // DOS 3.0+ internal - Perform Critical Error Interrupt
//	case 0x0b: // DOS 3.0+ internal - Signal Sharing Violation to User
//	case 0x0c: // DOS 3.0+ internal - Open Device and Set SFT Owner/Mode
	case 0x0d: // DOS 3.0+ internal - Get Date And Time
		{
			SYSTEMTIME time;
			FILETIME file_time;
			WORD dos_date, dos_time;
			MyGetLocalTime(&time);
			SystemTimeToFileTime(&time, &file_time);
			FileTimeToDosDateTime(&file_time, &dos_date, &dos_time);
			CPU_AX = dos_date;
			CPU_DX = dos_time;
		}
		break;
//	case 0x0e: // DOS 3.0+ internal - Mark All Disk Buffers Unreferenced
//	case 0x0f: // DOS 3.0+ internal - Make Buffer Most Recentry Used
//	case 0x10: // DOS 3.0+ internal - Find Unreferenced Disk Buffer
	case 0x11: // DOS 3.0+ internal - Normalize ASCIZ Filename
		{
			char path[MAX_PATH], *p;
			my_strcpy_s(path, sizeof(path), (char *)(mem + CPU_DS_BASE + CPU_SI));
			msdos_strupr(path);
			while((p = my_strchr(path, '/')) != NULL) {
				*p = '\\';
			}
			strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), path);
		}
		break;
	case 0x12: // DOS 3.0+ internal - Get Length Of ASCIZ String
		CPU_CX = (UINT16)strlen((char *)(mem + CPU_ES_BASE + CPU_DI));
		break;
	case 0x13: // DOS 3.0+ internal - Uppercase Character
		{
			char tmp[2] = {0};
			tmp[0] = CPU_READ_STACK();
			msdos_strupr(tmp);
			CPU_AL = tmp[0];
		}
		break;
	case 0x14: // DOS 3.0+ internal - Compare Far Pointers
		CPU_SET_Z_FLAG(CPU_DS_BASE + CPU_SI == CPU_ES_BASE + CPU_DI);
		CPU_SET_C_FLAG(CPU_DS_BASE + CPU_SI != CPU_ES_BASE + CPU_DI);
		break;
//	case 0x15: // DOS 3.0+ internal - Flush Buffer
	case 0x16: // DOS 3.0+ internal - Get System File Table Entry
		if(CPU_BX < max_files) {
			CPU_LOAD_SREG(CPU_ES_INDEX, SFT_TOP >> 4);
			CPU_DI = 6 + sizeof(sft_t) * CPU_BX;
			
			// update system file table
			sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * CPU_BX);
			if(file_handler[CPU_BX].valid) {
				process_t *process = msdos_process_info_get(current_psp);
				int count = 0;
				for(int i = 0; i < process->max_files; i++) {
					if(msdos_psp_get_file_table(i, current_psp) == CPU_BX) {
						count++;
					}
				}
				sft->ref_count = count ? count : 0xffff;
				sft->file_pos = _tell(CPU_BX);
				_lseek(CPU_BX, 0, SEEK_END);
				sft->file_size = _tell(CPU_BX);
				_lseek(CPU_BX, sft->file_pos, SEEK_SET);
			} else {
				memset(sft, 0, sizeof(sft_t));
			}
			CPU_SET_C_FLAG(0);
		} else {
			CPU_AX = 0x06;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x17: // DOS 3.0+ internal - Get Current Directory Structure For Drive
		{
			UINT16 drive = CPU_READ_STACK();
			if(drive < 26) {
				if(msdos_is_valid_drive(drive)) {
					msdos_cds_update(drive);
				}
				CPU_SI = 88 * drive;
				CPU_LOAD_SREG(CPU_DS_INDEX, CDS_TOP >> 4);
				CPU_SET_C_FLAG(0);
			} else {
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x18: // DOS 3.0+ internal - Get Caller's Registers
		CPU_LOAD_SREG(CPU_DS_INDEX, dos_caller_regs.w.h);
		CPU_SI = dos_caller_regs.w.l;
		break;
//	case 0x19: // DOS 3.0+ internal - Set Drive???
	case 0x1a: // DOS 3.0+ internal - Get File's Drive
		{
			const char *path = MyGetVolumePathNameA((const char *)(mem + CPU_DS_BASE + CPU_SI));
			if(strlen(path) >= 2 && path[1] == ':') {
				if(path[0] >= 'a' && path[0] <= 'z') {
					CPU_AL = path[0] - 'a' + 1;
				} else if(path[0] >= 'A' && path[0] <= 'Z') {
					CPU_AL = path[0] - 'A' + 1;
				} else {
					CPU_AL = 0xff; // invalid
				}
			} else {
				CPU_AL = 0x00; // default
			}
		}
		break;
	case 0x1b: // DOS 3.0+ internal - Set Year/Length Of February
		{
			int year = CPU_CX + 1980;
			CPU_AL = ((year % 4) == 0 && (year % 100) != 0 && (year % 400) == 0) ? 29 : 28;
		}
		break;
//	case 0x1c: // DOS 3.0+ internal - Check Sum Memory
//	case 0x1d: // DOS 3.0+ internal - Sum Memory
	case 0x1e: // DOS 3.0+ internal - Compare Filenames
		{
			char *path_1st = (char *)(mem + CPU_DS_BASE + CPU_SI), full_1st[MAX_PATH];
			char *path_2nd = (char *)(mem + CPU_ES_BASE + CPU_DI), full_2nd[MAX_PATH];
			if(MyGetFullPathNameA(path_1st, MAX_PATH, full_1st, NULL) != 0 && MyGetFullPathNameA(path_2nd, MAX_PATH, full_2nd, NULL) != 0) {
				CPU_SET_Z_FLAG(strcmp(full_1st, full_2nd) == 0);
			} else {
				CPU_SET_Z_FLAG(strcmp(path_1st, path_2nd) == 0);
			}
		}
		break;
	case 0x1f: // DOS 3.0+ internal - Build Current Directory Structure
		{
			UINT16 drive = CPU_READ_STACK();
			if(msdos_is_valid_drive(drive)) {
				msdos_cds_update(drive);
			}
			CPU_DI = 88 * drive;
			CPU_LOAD_SREG(CPU_ES_INDEX, CDS_TOP >> 4);
		}
		break;
	case 0x20: // DOS 3.0+ internal - Get Job File Table Entry
		{
			int fd = msdos_psp_get_file_table(CPU_BX, current_psp);
			
			if(fd < 20) {
				CPU_LOAD_SREG(CPU_ES_INDEX, current_psp);
				CPU_DI = (UINT16)(offsetof(psp_t, file_table) + fd);
				CPU_SET_C_FLAG(0);
			} else {
				CPU_AX = 0x06;
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x21:// DOS 3.0+ internal - Canonicalize File Name
		{
			const char *path = msdos_short_full_path((char *)(mem + CPU_DS_BASE + CPU_SI));
			strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), path);
		}
		break;
	case 0x22: // DOS 3.0+ internal - Set Extended Error Info
		{
			sda_t *sda = (sda_t *)(mem + SDA_TOP);
			if(*(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x00) != 0xff) {
				sda->extended_error_code = *(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x00);
			}
			if(*(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x01) != 0xff) {
				sda->error_class         = *(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x01);
			}
			if(*(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x02) != 0xff) {
				sda->suggested_action    = *(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x02);
			}
			if(*(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x03) != 0xff) {
				sda->locus_of_last_error = *(UINT8 *)(mem + CPU_SS_BASE + CPU_SI + 0x03);
			}
		}
		break;
	case 0x23: // DOS 3.0+ internal - Check If Character Device
		{
			char name[MAX_PATH] = {0};
			const char *src = (const char *)(mem + CPU_DS_BASE + CPU_SI);
			int len = 0;
			while(len < MAX_PATH - 1 && src[len] != '\0' && src[len] != ' ') {
				name[len] = src[len];
				len++;
			}
			name[len] = '\0';
			if(name[0] != '\0' && msdos_is_device_path(name)) {
				CPU_BH = (UINT8)(msdos_device_info(name) & 0xff);
				CPU_SET_C_FLAG(0);
			} else {
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x24: // DOS 3.0+ internal - Sharing Retry Delay
		Sleep((DWORD)sharing_retry_delay * 55);
		break;
	case 0x25: // DOS 3.0+ internal - Get Length Of ASCIZ String
		CPU_CX = (UINT16)strlen((char *)(mem + CPU_DS_BASE + CPU_SI));
		break;
	case 0x26: // DOS 3.3+ internal - Open File
		CPU_AL = CPU_CL;
		CPU_SET_C_FLAG(0);
		msdos_int_21h_3dh();
		break;
	case 0x27: // DOS 3.3+ internal - Close File
		CPU_SET_C_FLAG(0);
		msdos_int_21h_3eh();
		break;
	case 0x28: // DOS 3.3+ internal - Move File Pointer
		CPU_AX = CPU_BP;
		CPU_SET_C_FLAG(0);
		msdos_int_21h_42h();
		break;
	case 0x29: // DOS 3.3+ internal - Read From File
		CPU_SET_C_FLAG(0);
		msdos_int_21h_3fh();
		break;
	case 0x2a: // DOS 3.0+ internal - Set Fast Open Entry Point
		{
			static PAIR32 fastopen_entry = {0};
			if(fastopen_entry.dw == 0) {
				fastopen_entry.w.l = CPU_SI;
				fastopen_entry.w.h = CPU_DS;
				CPU_SET_C_FLAG(0);
			} else {
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x2b: // DOS 3.3+ internal - IOCTL
		CPU_AX = CPU_BP;
		CPU_SET_C_FLAG(0);
		msdos_int_21h_44h();
		break;
	case 0x2c: // DOS 3.3+ internal - Get Device Chain
		CPU_BX = DEVICE_TOP >> 4;
		CPU_AX = 22;
		break;
	case 0x2d: // DOS 3.3+ internal - Get Extended Error Code
		{
			sda_t *sda = (sda_t *)(mem + SDA_TOP);
			CPU_AX = sda->extended_error_code;
		}
		break;
	case 0x2e: // DOS 4.0+ internal - Get/Set Error Table Addresses
		if(CPU_DL == 0x00 || CPU_DL == 0x02 || CPU_DL == 0x04 || CPU_DL == 0x06) {
			if(true_major_version == 4) {
				CPU_LOAD_SREG(CPU_ES_INDEX, err_table_seg[CPU_DL >> 1]);
				CPU_DI = err_table_ofs[CPU_DL >> 1];
			} else if(true_major_version >= 5) {
				// DOS 5+ always returns 0001h
				CPU_LOAD_SREG(CPU_ES_INDEX, 0x0001);
				// DOS 5+ returns offset of error table within COMMAND.COM
				CPU_DI = 0x0000;
			}
		} else if(CPU_DL == 0x01 || CPU_DL == 0x03 || CPU_DL == 0x05 || CPU_DL == 0x07) {
			if(true_major_version == 4) {
				err_table_seg[CPU_DL >> 1] = CPU_ES;
				err_table_ofs[CPU_DL >> 1] = CPU_DI;
			} else if(true_major_version >= 5) {
				// DOS 5+ COMMAND.COM does not allow setting any of the addresses
			}
		} else if(CPU_DL == 0x08) {
			// dummy parameter error message read routine is at DUMMY_TOP + DUMMY_READ_ERR_MSG
			CPU_LOAD_SREG(CPU_ES_INDEX, DUMMY_TOP >> 4);
			CPU_DI = DUMMY_READ_ERR_MSG;
		}
		break;
	case 0x2f: // DOS 4.0+ internal - Set DOS Version Number To Return
		if(CPU_DX != 0) {
			((psp_t *)(mem + (current_psp << 4)))->dos_major_version = CPU_DL;
			((psp_t *)(mem + (current_psp << 4)))->dos_minor_version = CPU_DH;
		} else {
//			((psp_t *)(mem + (current_psp << 4)))->dos_major_version = true_major_version;
//			((psp_t *)(mem + (current_psp << 4)))->dos_minor_version = true_minor_version;
			((psp_t *)(mem + (current_psp << 4)))->dos_major_version = dos_major_version;
			((psp_t *)(mem + (current_psp << 4)))->dos_minor_version = dos_minor_version;
		}
		break;
//	case 0x30: // Windows95 - Find SFT Entry in Internal File Tables
//	case 0x31: // Windows95 - Set/Clear "Report Windows to DOS Programs" Flag
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_13h()
{
	static UINT16 prevDS = 0, prevDX = 0;
	static UINT16 prevES = 0, prevBX = 0;
	
	UINT16 tmpDS = CPU_DS;
	CPU_LOAD_SREG(CPU_DS_INDEX, prevDS);
	prevDS = tmpDS;
	
	UINT16 tmpDX = CPU_DX;
	CPU_DX = prevDX;
	prevDX = tmpDX;
	
	UINT16 tmpES = CPU_ES;
	CPU_LOAD_SREG(CPU_ES_INDEX, prevES);
	prevES = tmpES;
	
	UINT16 tmpBX = CPU_BX;
	CPU_BX = prevBX;
	prevBX = tmpBX;
}

inline void msdos_int_2fh_14h()
{
	switch(CPU_AL) {
	case 0x00:
		// NLSFUNC.COM is installed
		CPU_AL = 0xff;
		break;
	case 0x01:
	case 0x03:
		CPU_AL = 0x00;
		active_code_page = CPU_BX;
		msdos_nls_tables_update();
		break;
	case 0x02:
		CPU_AL = get_extended_country_info(CPU_BP);
		break;
	case 0x04:
		for(int i = 0;; i++) {
			if(country_table[i].code == CPU_DX) {
				get_country_info((country_info_t *)(mem + CPU_ES_BASE + CPU_DI), country_table[i].usPrimaryLanguage, country_table[i].usSubLanguage);
				break;
			} else if(country_table[i].code == -1) {
				get_country_info((country_info_t *)(mem + CPU_ES_BASE + CPU_DI));
				break;
			}
		}
		CPU_AL = 0x00;
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_15h()
{
	switch(CPU_AL) {
	case 0x00: // CD-ROM - Installation Check
		if(CPU_BX == 0x0000) {
#ifdef SUPPORT_MSCDEX
			// MSCDEX is installed
			CPU_BX = 0;
			for(int i = 0, n = 0; i < 26; i++) {
				if(msdos_is_cdrom_drive(i)) {
					if(CPU_BX == 0) {
						CPU_CX = i;
					}
					CPU_BX++;
				}
			}
#else
			// MSCDEX is not installed
//			CPU_AL = 0x00;
#endif
		} else {
			// GRAPHICS.COM is not installed
//			CPU_AL = 0x00;
		}
		break;
	case 0x0b:
		// this call is available from within DOSSHELL even if MSCDEX is not installed
		CPU_AX = msdos_is_cdrom_drive(CPU_CL) ? 0x5ad8 : 0x0000;
		CPU_BX = 0xadad;
		break;
	case 0x0d:
		for(int i = 0, n = 0; i < 26; i++) {
			if(msdos_is_cdrom_drive(i)) {
				mem[CPU_ES_BASE + CPU_BX + (n++)] = i;
			}
		}
		break;
	case 0xff:
		if(CPU_BX == 0x0000) {
			// CORELCDX is not installed
		} else {
			unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		if(CPU_BX == 0x0000) {
#ifdef SUPPORT_MSCDEX
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
#endif
		}
		break;
	}
}

inline void msdos_int_2fh_16h()
{
#if 0
	static char reg_file_path[MAX_PATH] = "C:\\WINDOWS\\SYSTEM.DAT";
#endif
	
	switch(CPU_AL) {
	case 0x00: // Windows - Windows Enhanced Mode Installation Check
		if(no_windows) {
			// neither Windows 3.x enhanced mode nor Windows/386 2.x running
//			CPU_AL = 0x00;
		} else {
			CPU_AL = win_major_version;
			CPU_AH = win_minor_version;
		}
		break;
	case 0x05: // Windows Enhanced Mode & 286 DOSX Init Broadcast
		// from DOSBox
		CPU_A20_LINE(1);
		break;
	case 0x06: // Windows Enhanced Mode & 286 DOSX Exit Broadcast
	case 0x08: // Windows Enhanced Mode Init Complete Broadcast
	case 0x09: // Windows Enhanced Mode Begin Exit Broadcast
		break;
	case 0x07: // Virtual Device Call API
		break;
	case 0x0a: // Windows - Identify Windows Version And Type
		if(!no_windows) {
			CPU_AX = 0x0000;
			CPU_BH = win_major_version;
			CPU_BL = win_minor_version;
//			CPU_CX = 0x0002; // standard
			CPU_CX = 0x0003; // enhanced
		}
		break;
	case 0x0b: // Windows 3.1 - Identify TSRs
		// no TRS, keep ES:DI = 0000h:0000h
	case 0x0e: // Windows 95 - Title - Get/Set Window/Application Title
	case 0x0f: // Windows 95 - Query Close
	case 0x10: // Windows 95 - Virtual Device Manager - Get API Entry Point
	case 0x11: // Windows 95 - Get Shell Information
	case 0x12: // Windows 95 - Query Unload
	case 0x13: // Windows 95 - Get System.dat Path
	case 0x14: // Windows 95 - Set System.dat Path
	case 0x15: // Windows 95 - Get Plug and Play Information
	case 0x81: // Windows 3+ - Begin Critical Section
	case 0x82: // Windows 3+ - End Critical Section
	case 0x85: // Windows 3+ - Switch VMs and Call Back
	case 0x86: // Windows 3+ - Detect DPMI Server
	case 0x87: // Windows 3+ - DPMI Installation Check
	case 0x8a: // Windows 3+ - Get DPMI Capabilities
		// function not supported, do not clear AX
		break;
#if 0
	case 0x11: // MS-DOS 7 kernel - Get Shess Parameters
		strcpy((char *)(mem + CPU_DS_BASE + CPU_DX), "COMMAND.COM");
		strcpy((char *)(mem + CPU_DS_BASE + CPU_SI + 1), "/P");
		mem[CPU_DS_BASE + CPU_SI] = (UINT8)strlen((char *)(mem + CPU_DS_BASE + CPU_SI + 1));
		CPU_AX = CPU_BX = 0x0000;
		break;
	case 0x13: // MS-DOS 7 kernel - Get SYSTEM.DAT (Registry File) Pathname
		strcpy((char *)(mem + CPU_ES_BASE + CPU_SI), reg_file_path);
		CPU_AX = 0x0000;
		CPU_CX = (UINT16)strlen(reg_file_path);
		break;
	case 0x14: // MS-DOS 7 kernel - Set SYSTEM.DAT (Registry File) Pathname
		my_strcpy_s(reg_file_path, sizeof(reg_file_path), (char *)(mem + CPU_ES_BASE + CPU_SI));
		CPU_AX = 0x0000;
		break;
#endif
	case 0x80: // Windows, DPMI - Release Current Virtual Machine Time-Slice
	case 0x89: // Windows 3+ - Kernel Idle Call
		InputSleep(10);
		CPU_AL = 0x00;
		break;
	case 0x83: // Windows 3+ - Get Current Virtual Machine ID
		if(!no_windows) {
			CPU_BX = 0x01; // system vm id
		}
		break;
	case 0x84: // Windows 3+ - Get Device API Entry Point
		if(!no_windows) {
			if(CPU_BX == 0x0005) { // VTD
				CPU_LOAD_SREG(CPU_ES_INDEX, DUMMY_TOP >> 4);
				CPU_DI = DUMMY_VXD_VTD;
			} else if(CPU_BX == 0x0017) { // SHELL
				CPU_LOAD_SREG(CPU_ES_INDEX, DUMMY_TOP >> 4);
				CPU_DI = DUMMY_VXD_SHELL;
			} else {
				CPU_LOAD_SREG(CPU_ES_INDEX, 0x0000);
				CPU_DI = 0x0000;
			}
		}
		break;
	case 0x8b: // Windows 3.1 - Set Focus to Specified Virtual Machine
		if(!no_windows && (CPU_BX == 0x0000 || CPU_BX == 0x0001)) {
			CPU_AX = 0x0000; // successful
		}
		break;
	case 0x8e: // Windows 95 - Title - Set/Clear Application/Window Title
		if(!no_windows) {
			CPU_AX = 0x00; // failed
		}
		break;
	case 0x8f:// Windows 95 - Close Awareness
		if(!no_windows) {
			switch(CPU_DH) {
			case 0x01: // Windows95 - Close Awareness - Query Close
//				CPU_AX = 0x0000; // close command selected but not yet acknowledged
//				CPU_AX = 0x0001; // close command issued and acknowledged
				CPU_AX = 0x168f; // close command not selected -- application should continue
				break;
			default:
				CPU_AX = 0x0000; // successful
				break;
			}
		}
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	}
}

inline void msdos_int_2fh_17h()
{
	static bool opened = false;
	bool func04h = (CPU_AL == 0x04);
	bool func04h_failed = true;
	HGLOBAL hMem = NULL;
	LPVOID lpLock = NULL;
	
	if(no_windows) {
		return;
	}
	switch(CPU_AL) {
	case 0x00: // WINOLDAP - Identify WinOldAp Version
		CPU_AX = 0x0101; // same as DOSVAXJ3
		break;
	case 0x01: // WINOLDAP - Open Clipboard
		CPU_AX = 0x0000;
		if(!opened && OpenClipboard(NULL)) {
			CPU_AX = 0x0001;
			opened = true;
			CloseClipboard();
		}
		break;
	case 0x02: // WINOLDAP - Empty Clipboard
		CPU_AX = 0x0000;
		if(OpenClipboard(NULL)) {
			if(EmptyClipboard()) {
				CPU_AX = 0x0001;
			}
			CloseClipboard();
		}
		break;
	case 0x03: // WINOLDAP - Set Clipboard Data
		CPU_AX = 0x0000;
		if((CPU_DX == 1 || CPU_DX == 7) && OpenClipboard(NULL)) {
			UINT uFormat = (CPU_DX == 1) ? CF_TEXT : CF_OEMTEXT;
			size_t size = strlen((const char *)(mem + CPU_ES_BASE + CPU_BX)) + 1;
			if(CPU_SI || CPU_CX) {
				size = min(size, (CPU_SI << 16) | CPU_CX);
			}
			UINT8 *term = mem + CPU_ES_BASE + CPU_BX + size - 1;
			if(*term++ != 0) {
				size++; // +1 is for null-termination
			}
			if((hMem = GlobalAlloc(GMEM_FIXED | GMEM_ZEROINIT, size)) != NULL){
				if((lpLock = GlobalLock(hMem)) != NULL) {
					UINT8 value = *term;
					*term = 0; // make the text null-terminated
					memcpy(lpLock, mem + CPU_ES_BASE + CPU_BX, size);
					*term = value;
					GlobalUnlock(hMem);
					EmptyClipboard();
					if(SetClipboardData(uFormat, hMem)) {
						CPU_AX = 0x0001;
					}
				} else {
					GlobalFree(hMem);
				}
			}
			CloseClipboard();
		}
		break;
	case 0x04: // WINOLDAP - Get Clipboard Data Size
	case 0x05: // WINOLDAP - Get Clipboard Data
		CPU_AX = 0x0000;
		if((CPU_DX == 1 || CPU_DX == 7) && OpenClipboard(NULL)) {
			UINT uFormat = (CPU_DX == 1) ? CF_TEXT : CF_OEMTEXT;
			if(IsClipboardFormatAvailable(uFormat)) {
				if((hMem = GetClipboardData(uFormat)) != NULL) {
					if((lpLock = GlobalLock(hMem)) != NULL) {
//						size_t size = GlobalSize(hMem);
						size_t size = strlen((const char *)lpLock) + 1;
						if(func04h) {
							// get size
							CPU_DX = (size >> 16) & 0xffff;
							CPU_AX = (size >>  0) & 0xffff;
							func04h_failed = false;
						} else {
							// get data
							memcpy(mem + CPU_ES_BASE + CPU_BX, lpLock, size);
							CPU_AX = 0x0001;
						}
						GlobalUnlock(hMem);
					}
				}
			}
			CloseClipboard();
		}
		if(func04h && func04h_failed) {
			CPU_AX = CPU_DX = 0x0000;
		}
		break;
	case 0x08: // WINOLDAP - Close Clipboard
		if(opened) {
			CPU_AX = 0x0001;
			opened = false;
		} else {
			CPU_AX = 0x0000;
		}
		break;
	case 0x09: // WINOLDAP - Compact Clipboard
		{
			DWORD size = msdos_mem_get_free(first_mcb) * 16;
			if(size < ((CPU_SI << 16) | CPU_CX)) {
				size = 0;
			}
			CPU_DX = (size >> 16) & 0xffff;
			CPU_AX = (size >>  0) & 0xffff;
		}
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x0000;
//		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_1ah()
{
	switch(CPU_AL) {
	case 0x00:
		if(ansi_sys) {
			// ANSI.SYS is installed
			CPU_AL = 0xff;
		}
		break;
	case 0x01:
		if(!ansi_sys) {
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		} else if(CPU_CL == 0x4a) {
			// select code page
			UINT16 cp = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2);
			if(active_code_page == cp || set_multibyte_code_page(cp) == 0) {
				if(active_code_page != cp) {
					active_code_page = cp;
					msdos_nls_tables_update();
					set_input_code_page(active_code_page);
					set_output_code_page(active_code_page);
				}
				CPU_SET_C_FLAG(0);
			} else {
				CPU_AX = 0x25; // code page mismatch / invalid
				CPU_SET_C_FLAG(1);
			}
		} else if(CPU_CL == 0x5f) {
			// set display information
			if(*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x02) >= 14) {
				int cur_width  = *(UINT16 *)(mem + 0x44a) + 0;
				int cur_height = *(UINT8  *)(mem + 0x484) + 1;
				int new_width  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0e);	// character columns
				int new_height = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x10);	// character rows
				
				if(cur_width != new_width || cur_height != new_height) {
					pcbios_set_console_size(new_width, new_height, true);
				}
			}
			CPU_SET_C_FLAG(0);
		} else if(CPU_CL == 0x6a) {
			// query selected code page
			CPINFO info;
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = 2;
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 2) = active_code_page;
			
			if(GetCPInfo(code_page_to_win32(active_code_page), &info) != 0 && info.MaxCharSize != 1) {
				for(int i = 0;; i++) {
					UINT8 lo = info.LeadByte[2 * i + 0];
					UINT8 hi = info.LeadByte[2 * i + 1];
					
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 4 + 4 * i + 0) = lo;
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 4 + 4 * i + 2) = hi;
					*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) = *(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0) + 4;
					
					if(lo == 0 && hi == 0) {
						break;
					}
				}
			}
			CPU_SET_C_FLAG(0);
		} else if(CPU_CL == 0x7f) {
			// get display information
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x00) = 0;	// level (0 for DOS 4.x-6.0)
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x01) = 0;	// reserved (0)
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x02) = 14;	// length of following data (14)
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x04) = 1;	// bit 0 set for blink, clear for intensity
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x06) = 1;	// mode type (1=text, 2=graphics)
			*(UINT8  *)(mem + CPU_DS_BASE + CPU_DX + 0x07) = 0;	// reserved (0)
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x08) = 4;	// 4 bits per pixel
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0a) =  8 * (*(UINT16 *)(mem + 0x44a) + 0);	// pixel columns
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0c) = 16 * (*(UINT8  *)(mem + 0x484) + 1);	// pixel rows
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x0e) = *(UINT16 *)(mem + 0x44a) + 0;		// character columns
			*(UINT16 *)(mem + CPU_DS_BASE + CPU_DX + 0x10) = *(UINT8  *)(mem + 0x484) + 1;		// character rows
			CPU_SET_C_FLAG(0);
		} else {
			unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_40h()
{
	switch(CPU_AL) {
	case 0x00:
		if(!no_windows) {
			// Windows 3+ - Get Virtual Device Driver (VDD) Capabilities
			CPU_AL = 0x01; // does not virtualize video access
		}
		break;
	case 0x07:
		if(!no_windows) {
			// Windows 3.x - Enable VDD Trapping of Video Registers
		}
		break;
	case 0x10:
		// OS/2 v2.0+ - Installation Check
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_43h()
{
	switch(CPU_AL) {
	case 0x00:
		// XMS is installed ?
#ifdef SUPPORT_XMS
		if(support_xms) {
			CPU_AL = 0x80;
		}
#endif
		break;
	case 0x08:
#ifdef SUPPORT_XMS
		if(support_xms) {
			CPU_AL = 0x43;
			CPU_BL = 0x01; // IBM PC/AT
			CPU_BH = 0x01; // Fast AT A20 switch time
		}
#endif
		break;
	case 0x10:
		CPU_LOAD_SREG(CPU_ES_INDEX, XMS_TOP >> 4);
		CPU_BX = 0x15;
		break;
	case 0xe0:
		// DOS Protected Mode Services (DPMS) v1.0 is not installed
		if(CPU_BX == 0x0000 && CPU_CX == 0x4450 && CPU_DX == 0x4d53) {
			break;
		}
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

#if 0
inline void msdos_int_2fh_48h()
{
	switch(CPU_AL) {
	case 0x00:
		// DOSKEY is installed
		CPU_AL = 0xaa02;
		break;
	case 0x10:
		msdos_int_21h_0ah();
		CPU_AX = 0x00;
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}
#endif

inline void msdos_int_2fh_4ah()
{
	switch(CPU_AL) {
#ifdef SUPPORT_HMA
	case 0x01: // DOS 5.0+ - Query Free HMA Space
		if(!is_hma_used_by_xms && !is_hma_used_by_int_2fh) {
			if(!msdos_is_hma_mcb_valid((hma_mcb_t *)(mem + 0xffff0 + 0x10))) {
				// restore first free MCB in HMA
				msdos_hma_mcb_create(0x10, 0, 0xffe0, 0);
			}
			int offset = 0xffff;
			if((CPU_BX = msdos_hma_mem_get_free(&offset)) != 0) {
				CPU_DI = offset + 0x10;
			} else {
				CPU_DI = 0xffff;
			}
		} else {
			// HMA is already used
			CPU_BX = 0;
			CPU_DI = 0xffff;
		}
		CPU_LOAD_SREG(CPU_ES_INDEX, 0xffff);
		break;
	case 0x02: // DOS 5.0+ - Allocate HMA Space
		if(!is_hma_used_by_xms && !is_hma_used_by_int_2fh) {
			if(!msdos_is_hma_mcb_valid((hma_mcb_t *)(mem + 0xffff0 + 0x10))) {
				// restore first free MCB in HMA
				msdos_hma_mcb_create(0x10, 0, 0xffe0, 0);
			}
			int size = CPU_BX, offset;
			if((size % 16) != 0) {
				size &= ~15;
				size += 16;
			}
			if((offset = msdos_hma_mem_alloc(size, current_psp)) != -1) {
				CPU_BX = size;
				CPU_DI = offset + 0x10;
				is_hma_used_by_int_2fh = true;
			} else {
				CPU_BX = 0;
				CPU_DI = 0xffff;
			}
		} else {
			// HMA is already used
			CPU_BX = 0;
			CPU_DI = 0xffff;
		}
		CPU_LOAD_SREG(CPU_ES_INDEX, 0xffff);
		break;
	case 0x03: // Windows95 - (De)Allocate HMA Memory Block
		if(CPU_DL == 0x00) {
			if(!is_hma_used_by_xms) {
				if(!msdos_is_hma_mcb_valid((hma_mcb_t *)(mem + 0xffff0 + 0x10))) {
					// restore first free MCB in HMA
					msdos_hma_mcb_create(0x10, 0, 0xffe0, 0);
					is_hma_used_by_int_2fh = false;
				}
				int size = CPU_BX, offset;
				if((size % 16) != 0) {
					size &= ~15;
					size += 16;
				}
				if((offset = msdos_hma_mem_alloc(size, CPU_CX)) != -1) {
//					CPU_BX = size;
					CPU_LOAD_SREG(CPU_ES_INDEX, 0xffff);
					CPU_DI = offset + 0x10;
					is_hma_used_by_int_2fh = true;
				} else {
					CPU_DI = 0xffff;
				}
			} else {
				CPU_DI = 0xffff;
			}
		} else if(CPU_DL == 0x01) {
			if(!is_hma_used_by_xms) {
				int size = CPU_BX;
				if((size % 16) != 0) {
					size &= ~15;
					size += 16;
				}
				if(msdos_hma_mem_realloc(CPU_ES_BASE + CPU_DI - 0xffff0 - 0x10, size) != -1) {
					// memory block address is not changed
				} else {
					CPU_DI = 0xffff;
				}
			} else {
				CPU_DI = 0xffff;
			}
		} else if(CPU_DL == 0x02) {
			if(!is_hma_used_by_xms) {
				if(!msdos_is_hma_mcb_valid((hma_mcb_t *)(mem + 0xffff0 + 0x10))) {
					// restore first free MCB in HMA
					msdos_hma_mcb_create(0x10, 0, 0xffe0, 0);
					is_hma_used_by_int_2fh = false;
				} else {
					msdos_hma_mem_free(CPU_ES_BASE + CPU_DI - 0xffff0 - 0x10);
					if(msdos_hma_mem_get_free(NULL) == 0xffe0) {
						is_hma_used_by_int_2fh = false;
					}
				}
			}
		} else {
			unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x04: // Windows95 - Get Start of HMA Memory Chain
		if(!is_hma_used_by_xms) {
			if(!msdos_is_hma_mcb_valid((hma_mcb_t *)(mem + 0xffff0 + 0x10))) {
				// restore first free MCB in HMA
				msdos_hma_mcb_create(0x10, 0, 0xffe0, 0);
				is_hma_used_by_int_2fh = false;
			}
			CPU_AX = 0x0000;
			CPU_LOAD_SREG(CPU_ES_INDEX, 0xffff);
			CPU_DI = 0x10;
		}
		break;
#else
	case 0x01:
	case 0x02:
		// HMA is already used
		CPU_BX = 0x0000;
		CPU_LOAD_SREG(CPU_ES_INDEX, 0xffff);
		CPU_DI = 0xffff;
		break;
	case 0x03:
		// unable to allocate
		CPU_DI = 0xffff;
		break;
	case 0x04:
		// function not supported, do not clear AX
		break;
#endif
	case 0x10:
		switch(CPU_BX) {
		case 0x0000:
		case 0x0001:
		case 0x0002:
		case 0x0003:
		case 0x0004:
		case 0x0005:
		case 0x0006:
		case 0x0007:
		case 0x0008:
		case 0x000a:
		case 0x1234:
			// SMARTDRV v4.00+ is not installed
			break;
		default:
			unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x11:
		switch(CPU_BX) {
		case 0x0000:
		case 0x0001:
		case 0x0002:
		case 0x0003:
		case 0x0004:
		case 0x0005:
		case 0x0006:
		case 0x0007:
		case 0x0008:
		case 0x0009:
		case 0x000a:
		case 0x000b:
		case 0xfffe:
		case 0xffff:
			// DBLSPACE.BIN is not installed
			break;
		default:
			unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x12:
		if(CPU_CX == 0x4d52 && CPU_DX == 0x4349) {
			// Microsoft Realtime Compression Interface (MRCI) is not installed
		} else if(CPU_CX == 0x5354 && CPU_DX == 0x4143) {
			// Stacker 4 LZS Compression Interface (LZSAPI) is not installed
		} else {
			unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AX = 0x01;
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x13:
		// DBLSPACE.BIN is not installed
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	}
}

inline void msdos_int_2fh_4bh()
{
	switch(CPU_AL) {
	case 0x01:
	case 0x02:
		// Task Switcher is not installed
		break;
	case 0x03:
		// this call is available from within DOSSHELL even if the task switcher is not installed
		CPU_AX = CPU_BX = 0x0000; // no more avaiable switcher id
		break;
	case 0x04:
		CPU_BX = 0x0000; // free switcher id successfully
		break;
	case 0x05:
		CPU_BX = 0x0000; // no instance data chain
		CPU_LOAD_SREG(CPU_ES_INDEX, 0x0000);
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_4fh()
{
	switch(CPU_AL) {
	case 0x00:
		// BILING is installed
		CPU_AX = 0x0000;
		CPU_DL = 0x01;	// major version
		CPU_DH = 0x00;	// minor version
		break;
	case 0x01:
		CPU_AX = 0x0000;
		CPU_BX = active_code_page;
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_55h()
{
	switch(CPU_AL) {
	case 0x00:
#if 0
		// COMMAND.COM interface is installed
		CPU_AX = 0x0000;
#endif
		break;
	case 0x01:
//		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_74h()
{
	switch(CPU_AL) {
	case 0x76:
		// Check if this is MS-DOS Player (0=VTDOS 2=DOSVAXJ3)
		CPU_AX = 0x01;
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_adh()
{
	switch(CPU_AL) {
	case 0x00:
		// DISPLAY.SYS is installed
		CPU_AL = 0xff;
		CPU_BX = 0x100; // ???
		break;
	case 0x01:
		active_code_page = CPU_BX;
		msdos_nls_tables_update();
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(0);
		break;
	case 0x02:
		CPU_BX = active_code_page;
		CPU_SET_C_FLAG(0);
		break;
	case 0x03:
		// FIXME
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 0) = 1;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 2) = 3;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4) = 1;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 6) = active_code_page;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 8) = active_code_page;
		CPU_SET_C_FLAG(0);
		break;
	case 0x80:
		// KEYB.COM is not installed
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_aeh()
{
	switch(CPU_AL) {
	case 0x00:
		// FIXME: we need to check the given command line
		CPU_AL = 0x00; // the command should be executed as usual
//		CPU_AL = 0xff; // this command is a TSR extension to COMMAND.COM
		break;
	case 0x01:
		{
			char command[MAX_PATH];
			memset(command, 0, sizeof(command));
			memcpy(command, mem + CPU_DS_BASE + CPU_SI + 1, mem[CPU_DS_BASE + CPU_SI]);
			
			param_block_t *param = (param_block_t *)(mem + WORK_TOP);
			param->env_seg = 0;
			param->cmd_line.w.l = 56;
			param->cmd_line.w.h = (WORK_TOP >> 4);
			param->fcb1.w.l = 24;
			param->fcb1.w.h = (WORK_TOP >> 4);
			param->fcb2.w.l = 40;
			param->fcb2.w.h = (WORK_TOP >> 4);
			
			char tmp[MAX_PATH], argv[2][MAX_PATH];
			int argc = 0;
			memset(tmp, 0, sizeof(tmp));
			memcpy(tmp, mem + CPU_DS_BASE + CPU_BX + 2, mem[CPU_DS_BASE + CPU_BX + 1]);
			char *token = my_strtok(tmp, " ");
			for(; token && argc < 2;) {
				if(strlen(token) != 0) {
					my_strcpy_s(argv[argc++], sizeof(argv[0]), token);
				}
				token = my_strtok(NULL, " ");
			}
			for(int i = 0, tmp_ofs = 24; i < 2; i++, tmp_ofs += 16) {
				fcb_t *fcb = (fcb_t *)(mem + WORK_TOP + tmp_ofs);
				if(i < argc) {
					msdos_init_fcb_in_psp(fcb, argv[i]);
				} else {
					msdos_init_fcb_in_psp(fcb, NULL);
				}
			}
			
			cmd_line_t *cmd_line = (cmd_line_t *)(mem + WORK_TOP + 56);
			cmd_line->len = mem[CPU_DS_BASE + CPU_BX + 1];
			memcpy(cmd_line->cmd, mem + CPU_DS_BASE + CPU_BX + 2, cmd_line->len);
			cmd_line->cmd[cmd_line->len] = 0x0d;
			
			try {
				msdos_process_exec(command, param, 0);
			} catch(...) {
				fatalerror("failed to start '%s' by int 2Fh, AX=AE01h\n", command);
			}
		}
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_2fh_b7h()
{
	switch(CPU_AL) {
	case 0x00: // Installation Check
	case 0x02: // Get Version
		// APPEND is not installed
//		CPU_AL = 0x00;
		break;
	case 0x06: // Get APPEND Function State
		CPU_BX = 0x0000;
		break;
	case 0x07: // Set APPEND Function State
	case 0x11: // Set Return Found Name State
		// COMMAND.COM calls these services without checking APPEND is installed
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	}
}

inline void msdos_int_2fh_b8h()
{
	switch(CPU_AL) {
	case 0x00: // NETWORK - Installation Check
		CPU_AL = 0xff; // installed
		CPU_BX = 0x0008; // workstation / redirector
		break;
	case 0x09: // NETWORK - Get Version
		CPU_AX = 0x0101; // version 1.1
		break;
	default:
		unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AX = 0x01;
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_int_33h_0000h()
{
	CPU_AX = 0xffff; // hardware/driver installed
	CPU_BX = MAX_MOUSE_BUTTONS;
}

inline void msdos_int_33h_0001h()
{
	if(mouse.hidden > 0) {
		mouse.hidden--;
	}
	if(mouse.hidden == 0) {
		WORD bx = CPU_BX;
		CPU_AX = 0x0000;
		CPU_BX = 0x0100;
		pcbios_int_15h_c2h();
		CPU_BX = bx;
	}
	CPU_AX = 0xffff;
}

inline void msdos_int_33h_0002h()
{
	mouse.hidden++;
	if(!mouse.call_addr.dw || !(mouse.call_mask & 0x7f)) {
		WORD bx = CPU_BX;
		CPU_AX = 0x0000;
		CPU_BX = 0x0000;
		pcbios_int_15h_c2h();
		CPU_BX = bx;
	}
}

inline void msdos_int_33h_0003h()
{
	if(!mouse.enabled_ps2) { // if this is called then enable the mouse, zzt requires this
		CPU_AX = 0x0000;
		CPU_BX = 0x0100;
		pcbios_int_15h_c2h();
	}
//	if(mouse.hidden > 0) {
		update_console_input();
//	}
	CPU_BX = mouse.get_buttons();
	CPU_CX = max(mouse.min_position.x & ~7, min(mouse.max_position.x & ~7, mouse.position.x));
	CPU_DX = max(mouse.min_position.y & ~7, min(mouse.max_position.y & ~7, mouse.position.y));
}

inline void msdos_int_33h_0004h()
{
	mouse.position.x = CPU_CX;
	mouse.position.y = CPU_DX;
}

inline void msdos_int_33h_0005h()
{
//	if(mouse.hidden > 0) {
		update_console_input();
//	}
	if(CPU_BX < MAX_MOUSE_BUTTONS) {
		int idx = CPU_BX;
		CPU_BX = min(mouse.buttons[idx].pressed_times, 0x7fff);
		CPU_CX = max(mouse.min_position.x & ~7, min(mouse.max_position.x & ~7, mouse.buttons[idx].pressed_position.x));
		CPU_DX = max(mouse.min_position.y & ~7, min(mouse.max_position.y & ~7, mouse.buttons[idx].pressed_position.y));
		mouse.buttons[idx].pressed_times = 0;
	} else {
		CPU_BX = CPU_CX = CPU_DX = 0x0000;
	}
	CPU_AX = mouse.get_buttons();
}

inline void msdos_int_33h_0006h()
{
//	if(mouse.hidden > 0) {
		update_console_input();
//	}
	if(CPU_BX < MAX_MOUSE_BUTTONS) {
		int idx = CPU_BX;
		CPU_BX = min(mouse.buttons[idx].released_times, 0x7fff);
		CPU_CX = max(mouse.min_position.x & ~7, min(mouse.max_position.x & ~7, mouse.buttons[idx].released_position.x));
		CPU_DX = max(mouse.min_position.y & ~7, min(mouse.max_position.y & ~7, mouse.buttons[idx].released_position.y));
		mouse.buttons[idx].released_times = 0;
	} else {
		CPU_BX = CPU_CX = CPU_DX = 0x0000;
	}
	CPU_AX = mouse.get_buttons();
}

inline void msdos_int_33h_0007h()
{
	mouse.min_position.x = min(CPU_CX, CPU_DX);
	mouse.max_position.x = max(CPU_CX, CPU_DX);
}

inline void msdos_int_33h_0008h()
{
	mouse.min_position.y = min(CPU_CX, CPU_DX);
	mouse.max_position.y = max(CPU_CX, CPU_DX);
}

inline void msdos_int_33h_0009h()
{
	mouse.hot_spot[0] = CPU_BX;
	mouse.hot_spot[1] = CPU_CX;
}

inline void msdos_int_33h_000ah()
{
	mouse.screen_mask = CPU_CX;
	mouse.cursor_mask = CPU_DX;
}

inline void msdos_int_33h_000bh()
{
//	if(mouse.hidden > 0) {
		update_console_input();
//	}
	int dx = (mouse.position.x - mouse.prev_position.x) * mouse.mickey.x / 8;
	int dy = (mouse.position.y - mouse.prev_position.y) * mouse.mickey.y / 8;
	mouse.prev_position.x = mouse.position.x;
	mouse.prev_position.y = mouse.position.y;
	CPU_CX = dx;
	CPU_DX = dy;
}

inline void msdos_int_33h_000ch()
{
	mouse.call_mask = CPU_CX;
	mouse.call_addr.w.l = CPU_DX;
	mouse.call_addr.w.h = CPU_ES;
	int bx = CPU_BX;
	if(mouse.call_addr.dw && (mouse.call_mask & 0x7f)) {
		CPU_BX = 0x0100;
	} else {
		CPU_BX = 0x0000;
	}
	CPU_AX = 0;
	pcbios_int_15h_c2h();
	CPU_BX = bx;
}

inline void msdos_int_33h_000fh()
{
	mouse.mickey.x = CPU_CX;
	mouse.mickey.y = CPU_DX;
}

inline void msdos_int_33h_0011h()
{
	CPU_AX = 0xffff;
	CPU_BX = MAX_MOUSE_BUTTONS;
}

inline void msdos_int_33h_0014h()
{
	UINT16 old_mask = mouse.call_mask;
	UINT16 old_ofs = mouse.call_addr.w.l;
	UINT16 old_seg = mouse.call_addr.w.h;
	
	mouse.call_mask = CPU_CX;
	mouse.call_addr.w.l = CPU_DX;
	mouse.call_addr.w.h = CPU_ES;
	
	CPU_CX = old_mask;
	CPU_DX = old_ofs;
	CPU_LOAD_SREG(CPU_ES_INDEX, old_seg);
	int bx = CPU_BX;
	if(mouse.call_addr.dw && (mouse.call_mask & 0x7f)) {
		CPU_BX = 0x0100;
	} else {
		CPU_BX = 0x0000;
	}
	CPU_AX = 0;
	pcbios_int_15h_c2h();
	CPU_BX = bx;
}

inline void msdos_int_33h_0015h()
{
	CPU_BX = sizeof(mouse);
}

inline void msdos_int_33h_0016h()
{
	memcpy(mem + CPU_ES_BASE + CPU_DX, &mouse, sizeof(mouse));
}

inline void msdos_int_33h_0017h()
{
	memcpy(&mouse, mem + CPU_ES_BASE + CPU_DX, sizeof(mouse));
}

inline void msdos_int_33h_0018h()
{
	for(int i = 0; i < 8; i++) {
		if(CPU_CX & (1 << i)) {
			if(mouse.call_addr_alt[i].dw && !(CPU_DX == 0 && CPU_ES == 0)) {
				// event handler already exists
				CPU_AX = 0xffff;
				break;
			}
			mouse.call_addr_alt[i].w.l = CPU_DX;
			mouse.call_addr_alt[i].w.h = CPU_ES;
		}
	}
}

inline void msdos_int_33h_0019h()
{
	UINT16 call_mask = CPU_CX;
	
	CPU_CX = 0;
	
	for(int i = 0; i < 8; i++) {
		if((call_mask & (1 << i)) && mouse.call_addr_alt[i].dw) {
			for(int j = 0; j < 8; j++) {
				if((call_mask & (1 << j)) && mouse.call_addr_alt[i].dw == mouse.call_addr_alt[j].dw) {
					CPU_CX |= (1 << j);
				}
			}
			CPU_DX = mouse.call_addr_alt[i].w.l;
			CPU_BX = mouse.call_addr_alt[i].w.h;
			break;
		}
	}
}

inline void msdos_int_33h_001ah()
{
	mouse.sensitivity[0] = CPU_BX;
	mouse.sensitivity[1] = CPU_CX;
	mouse.sensitivity[2] = CPU_DX;
}

inline void msdos_int_33h_001bh()
{
	CPU_BX = mouse.sensitivity[0];
	CPU_CX = mouse.sensitivity[1];
	CPU_DX = mouse.sensitivity[2];
}

inline void msdos_int_33h_001dh()
{
	mouse.display_page = CPU_BX;
}

inline void msdos_int_33h_001eh()
{
	CPU_BX = mouse.display_page;
}

inline void msdos_int_33h_001fh()
{
	// from DOSBox
	CPU_BX = 0x0000;
	CPU_LOAD_SREG(CPU_ES_INDEX, 0x0000);
	mouse.enabled = false;
	mouse.old_hidden = mouse.hidden;
	mouse.hidden = 1;
}

inline void msdos_int_33h_0020h()
{
	// from DOSBox
	mouse.enabled = true;
	mouse.hidden = mouse.old_hidden;
}

inline void msdos_int_33h_0021h()
{
	CPU_AX = 0xffff;
	CPU_BX = MAX_MOUSE_BUTTONS;
}

inline void msdos_int_33h_0022h()
{
	mouse.language = CPU_BX;
}

inline void msdos_int_33h_0023h()
{
	CPU_BX = mouse.language;
}

inline void msdos_int_33h_0024h()
{
	CPU_BX = 0x0805; // V8.05
	CPU_CX = 0x0400; // PS/2
}

inline void msdos_int_33h_0025h()
{
	CPU_AX = 0x8000; // driver (not TSR), software text cursor
}

inline void msdos_int_33h_0026h()
{
	CPU_BX = 0x0000;
	CPU_CX = mouse.max_position.x;
	CPU_DX = mouse.max_position.y;
}

inline void msdos_int_33h_0027h()
{
//	if(mouse.hidden > 0) {
		update_console_input();
//	}
	int dx = (mouse.position.x - mouse.prev_position.x) * mouse.mickey.x / 8;
	int dy = (mouse.position.y - mouse.prev_position.y) * mouse.mickey.y / 8;
	mouse.prev_position.x = mouse.position.x;
	mouse.prev_position.y = mouse.position.y;
	CPU_AX = mouse.screen_mask;
	CPU_BX = mouse.cursor_mask;
	CPU_CX = dx;
	CPU_DX = dy;
}

inline void msdos_int_33h_0028h()
{
	if(CPU_CX != 0) {
		UINT8 tmp = CPU_AL;
		CPU_AL = CPU_CL;
		if(!restore_console_size) {
			change_console_size(scr_width, scr_height);
		}
		pcbios_int_10h_00h();
		CPU_AL = tmp;
	}
	CPU_CL = 0x00; // successful
}

inline void msdos_int_33h_0029h()
{
	switch(CPU_CX) {
	case 0x0000:
		CPU_CX = 0x0003;
		sprintf((char *)(mem + WORK_TOP), "TEXT Mode (80x25)$");
		break;
	case 0x0003:
		CPU_CX = 0x0070;
		sprintf((char *)(mem + WORK_TOP), "V-TEXT Mode (%dx%d)$", scr_width, scr_height);
		break;
	case 0x0070:
		CPU_CX = 0x0071;
		sprintf((char *)(mem + WORK_TOP), "Extended CGA V-TEXT Mode (%dx%d)$", scr_width, scr_height);
		break;
	case 0x0071:
		CPU_CX = 0x0073;
		sprintf((char *)(mem + WORK_TOP), "Extended CGA TEXT Mode (80x25)$");
		break;
	default:
		CPU_CX = 0x0000;
		break;
	}
	if(CPU_CX != 0) {
		CPU_LOAD_SREG(CPU_DS_INDEX, WORK_TOP >> 4);
	} else {
		CPU_LOAD_SREG(CPU_DS_INDEX, 0x0000);
	}
	CPU_DX = 0x0000;
}

inline void msdos_int_33h_002ah()
{
	CPU_AX = -mouse.hidden;
	CPU_BX = mouse.hot_spot[0];
	CPU_CX = mouse.hot_spot[1];
	CPU_DX = 4; // PS/2
}

inline void msdos_int_33h_0031h()
{
	CPU_AX = mouse.min_position.x;
	CPU_BX = mouse.min_position.y;
	CPU_CX = mouse.max_position.x;
	CPU_DX = mouse.max_position.y;
}

inline void msdos_int_33h_0032h()
{
	CPU_AX = 0;
	CPU_AX |= 0x8000; // 0025h
	CPU_AX |= 0x4000; // 0026h
	CPU_AX |= 0x2000; // 0027h
//	CPU_AX |= 0x1000; // 0028h
//	CPU_AX |= 0x0800; // 0029h
	CPU_AX |= 0x0400; // 002ah
//	CPU_AX |= 0x0200; // 002bh
//	CPU_AX |= 0x0100; // 002ch
//	CPU_AX |= 0x0080; // 002dh
//	CPU_AX |= 0x0040; // 002eh
	CPU_AX |= 0x0020; // 002fh
//	CPU_AX |= 0x0010; // 0030h
	CPU_AX |= 0x0008; // 0031h
	CPU_AX |= 0x0004; // 0032h
//	CPU_AX |= 0x0002; // 0033h
//	CPU_AX |= 0x0001; // 0034h
}

inline void msdos_int_33h_004dh()
{
	strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), "Copyright 2017 MS-DOS Player");
}

inline void msdos_int_33h_006dh()
{
	*(UINT8 *)(mem + CPU_ES_BASE + CPU_DI + 0) = 0x08; // V8.05
	*(UINT8 *)(mem + CPU_ES_BASE + CPU_DI + 1) = 0x05;
}

inline void msdos_int_67h_40h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else {
		CPU_AH = 0x00;
	}
}

inline void msdos_int_67h_41h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else {
		CPU_AH = 0x00;
		CPU_BX = EMS_TOP >> 4;
	}
}

inline void msdos_int_67h_42h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else {
		CPU_AH = 0x00;
		CPU_BX = free_ems_pages;
		CPU_DX = MAX_EMS_PAGES;
	}
}

inline void msdos_int_67h_43h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_BX > MAX_EMS_PAGES) {
		CPU_AH = 0x87;
	} else if(CPU_BX > free_ems_pages) {
		CPU_AH = 0x88;
	} else if(CPU_BX == 0) {
		CPU_AH = 0x89;
	} else {
		for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
			if(!ems_handles[i].allocated) {
				ems_allocate_pages(i, CPU_BX);
				CPU_AH = 0x00;
				CPU_DX = i;
				return;
			}
		}
		CPU_AH = 0x85;
	}
}

inline void msdos_int_67h_44h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(!(CPU_BX == 0xffff || CPU_BX < ems_handles[CPU_DX].pages)) {
		CPU_AH = 0x8a;
//	} else if(!(CPU_AL < 4)) {
//		CPU_AH = 0x8b;
	} else if(CPU_BX == 0xffff) {
		ems_unmap_page(CPU_AL & 3);
		CPU_AH = 0x00;
	} else {
		ems_map_page(CPU_AL & 3, CPU_DX, CPU_BX);
		CPU_AH = 0x00;
	}
}

inline void msdos_int_67h_45h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else {
		ems_release_pages(CPU_DX);
		CPU_AH = 0x00;
	}
}

inline void msdos_int_67h_46h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else {
//		CPU_AX = 0x0032; // EMS 3.2
		CPU_AX = 0x0040; // EMS 4.0
	}
}

inline void msdos_int_67h_47h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(ems_handles[CPU_DX].ems_pages_stored) {
		CPU_AH = 0x8d;
	} else {
		for(int i = 0; i < 4; i++) {
			ems_handles[CPU_DX].stored[i].page = ems_pages[i].page;
			ems_handles[CPU_DX].stored[i].handle = ems_pages[i].handle;
			ems_handles[CPU_DX].stored[i].mapped = ems_pages[i].mapped;
		}
		ems_handles[CPU_DX].ems_pages_stored = true;
		CPU_AH = 0x00;
	}
}

inline void msdos_int_67h_48h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(!ems_handles[CPU_DX].ems_pages_stored) {
		CPU_AH = 0x8e;
	} else {
		for(int i = 0; i < 4; i++) {
			if(ems_handles[CPU_DX].stored[i].mapped) {
				ems_map_page(i, ems_handles[CPU_DX].stored[i].handle, ems_handles[CPU_DX].stored[i].page);
			} else {
				ems_unmap_page(i);
			}
		}
		ems_handles[CPU_DX].ems_pages_stored = false;
		CPU_AH = 0x00;
	}
}

inline void msdos_int_67h_4bh()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else {
		CPU_AH = 0x00;
		CPU_BX = 0;
		for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
			if(ems_handles[i].allocated) {
				CPU_BX++;
			}
		}
	}
}

inline void msdos_int_67h_4ch()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else {
		CPU_AH = 0x00;
		CPU_BX = ems_handles[CPU_DX].pages;
	}
}

inline void msdos_int_67h_4dh()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else {
		CPU_AH = 0x00;
		CPU_BX = 0;
		for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
			if(ems_handles[i].allocated) {
				*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * CPU_BX + 0) = i;
				*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * CPU_BX + 2) = ems_handles[i].pages;
				CPU_BX++;
			}
		}
	}
}

inline void msdos_int_67h_4eh()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00 || CPU_AL == 0x01 || CPU_AL == 0x02) {
		if(CPU_AL == 0x00 || CPU_AL == 0x02) {
			// save page map
			for(int i = 0; i < 4; i++) {
				*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * i + 0) = ems_pages[i].mapped ? ems_pages[i].handle : 0xffff;
				*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * i + 2) = ems_pages[i].mapped ? ems_pages[i].page   : 0xffff;
			}
		}
		if(CPU_AL == 0x01 || CPU_AL == 0x02) {
			// restore page map
			for(int i = 0; i < 4; i++) {
				UINT16 handle = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 4 * i + 0);
				UINT16 page   = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 4 * i + 2);
				
				if(handle >= 1 && handle <= MAX_EMS_HANDLES && ems_handles[handle].allocated && page < ems_handles[handle].pages) {
					ems_map_page(i, handle, page);
				} else {
					ems_unmap_page(i);
				}
			}
		}
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x03) {
		CPU_AH = 0x00;
		CPU_AL = 4 * 4;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_4fh()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00) {
		int count = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI);
		
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI) = count;
		for(int i = 0; i < count; i++) {
			UINT16 segment  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 2 + 2 * i);
			UINT16 physical = ((segment << 4) - EMS_TOP) / 0x4000;
			
//			if(!(physical < 4)) {
//				CPU_AH = 0x8b;
//				return;
//			}
			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 2 + 6 * i + 0) = segment;
			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 2 + 6 * i + 2) = ems_pages[physical & 3].mapped ? ems_pages[physical & 3].handle : 0xffff;
			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 2 + 6 * i + 4) = ems_pages[physical & 3].mapped ? ems_pages[physical & 3].page   : 0xffff;
		}
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x01) {
		int count = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI);
		
		for(int i = 0; i < count; i++) {
			UINT16 segment  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 2 + 6 * i + 0);
			UINT16 physical = ((segment << 4) - EMS_TOP) / 0x4000;
			UINT16 handle   = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 2 + 6 * i + 2);
			UINT16 logical  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 2 + 6 * i + 4);
			
//			if(!(physical < 4)) {
//				CPU_AH = 0x8b;
//				return;
//			} else
			if(handle >= 1 && handle <= MAX_EMS_HANDLES && ems_handles[handle].allocated && logical < ems_handles[handle].pages) {
				ems_map_page(physical & 3, handle, logical);
			} else {
				ems_unmap_page(physical & 3);
			}
		}
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x02) {
		CPU_AH = 0x00;
		CPU_AL = 2 + CPU_BX * 6;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_50h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(CPU_AL == 0x00 || CPU_AL == 0x01) {
		for(int i = 0; i < CPU_CX; i++) {
			int logical  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 4 * i + 0);
			int physical = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 4 * i + 2);
			
			if(CPU_AL == 0x01) {
				physical = ((physical << 4) - EMS_TOP) / 0x4000;
			}
//			if(!(physical < 4)) {
//				CPU_AH = 0x8b;
//				return;
//			} else
			if(logical == 0xffff) {
				ems_unmap_page(physical & 3);
			} else if(logical < ems_handles[CPU_DX].pages) {
				ems_map_page(physical & 3, CPU_DX, logical);
			} else {
				CPU_AH = 0x8a;
				return;
			}
		}
		CPU_AH = 0x00;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_51h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(CPU_BX > MAX_EMS_PAGES) {
		CPU_AH = 0x87;
	} else if(CPU_BX > free_ems_pages + ems_handles[CPU_DX].pages) {
		CPU_AH = 0x88;
	} else {
		ems_reallocate_pages(CPU_DX, CPU_BX);
		CPU_AH = 0x00;
	}
}

inline void msdos_int_67h_52h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
//	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
//		CPU_AH = 0x83;
	} else if(CPU_AL == 0x00) {
		CPU_AL = 0x00; // handle is volatile
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x01) {
		if(CPU_BL == 0x00) {
			CPU_AH = 0x00;
		} else {
			CPU_AH = 0x90; // undefined attribute type
		}
	} else if(CPU_AL == 0x02) {
		CPU_AL = 0x00; // only volatile handles supported
		CPU_AH = 0x00;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_53h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(CPU_AL == 0x00) {
		memcpy(mem + CPU_ES_BASE + CPU_DI, ems_handles[CPU_DX].name, 8);
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x01) {
		for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
			if(ems_handles[i].allocated && memcmp(ems_handles[CPU_DX].name, mem + CPU_DS_BASE + CPU_SI, 8) == 0) {
				CPU_AH = 0xa1;
				return;
			}
		}
		CPU_AH = 0x00;
		memcpy(ems_handles[CPU_DX].name, mem + CPU_DS_BASE + CPU_SI, 8);
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_54h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00) {
		for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
			if(ems_handles[i].allocated) {
				memcpy(mem + CPU_ES_BASE + CPU_DI + 10 * i + 2, ems_handles[i].name, 8);
			} else {
				memset(mem + CPU_ES_BASE + CPU_DI + 10 * i + 2, 0, 8);
			}
			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 10 * i + 0) = i;
		}
		CPU_AH = 0x00;
		CPU_AL = MAX_EMS_HANDLES;
	} else if(CPU_AL == 0x01) {
		CPU_AH = 0xa0; // not found
		for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
			if(ems_handles[i].allocated && memcmp(ems_handles[CPU_DX].name, mem + CPU_DS_BASE + CPU_SI, 8) == 0) {
				CPU_AH = 0x00;
				CPU_DX = i;
				break;
			}
		}
	} else if(CPU_AL == 0x02) {
		CPU_AH = 0x00;
		CPU_BX = MAX_EMS_HANDLES;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_55h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(CPU_AL == 0x00 || CPU_AL == 0x01) {
		UINT16 jump_ofs = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0);
		UINT16 jump_seg = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 2);
		UINT8  entries  = *(UINT8  *)(mem + CPU_DS_BASE + CPU_SI + 4);
		UINT16 map_ofs  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 5);
		UINT16 map_seg  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 7);
		
		for(int i = 0; i < (int)entries; i++) {
			int logical  = *(UINT16 *)(mem + (map_seg << 4) + map_ofs + 4 * i + 0);
			int physical = *(UINT16 *)(mem + (map_seg << 4) + map_ofs + 4 * i + 2);
			
			if(CPU_AL == 0x01) {
				physical = ((physical << 4) - EMS_TOP) / 0x4000;
			}
//			if(!(physical < 4)) {
//				CPU_AH = 0x8b;
//				return;
//			} else
			if(logical == 0xffff) {
				ems_unmap_page(physical & 3);
			} else if(logical < ems_handles[CPU_DX].pages) {
				ems_map_page(physical & 3, CPU_DX, logical);
			} else {
				CPU_AH = 0x8a;
				return;
			}
		}
		CPU_JMP_FAR(jump_seg, jump_ofs);
		CPU_AH = 0x00;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_56h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x02) {
		CPU_BX = (2 + 2) * 4;
		CPU_AH = 0x00;
	} else if(!(CPU_DX >= 1 && CPU_DX <= MAX_EMS_HANDLES && ems_handles[CPU_DX].allocated)) {
		CPU_AH = 0x83;
	} else if(CPU_AL == 0x00 || CPU_AL == 0x01) {
		UINT16 call_ofs    = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI +  0);
		UINT16 call_seg    = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI +  2);
		UINT8  new_entries = *(UINT8  *)(mem + CPU_DS_BASE + CPU_SI +  4);
		UINT16 new_map_ofs = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI +  5);
		UINT16 new_map_seg = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI +  7);
#if 0
		UINT8  old_entries = *(UINT8  *)(mem + CPU_DS_BASE + CPU_SI +  9);
		UINT16 old_map_ofs = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 10);
		UINT16 old_map_seg = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 12);
#endif
		UINT16 handles[4], pages[4];
		
		// alter page map and call routine is at DUMMY_TOP + DUMMY_ALT_PAGE_MAP
		if(!(call_seg == 0 && call_ofs == 0)) {
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 0] = 0x9a;	// call far
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 1] = (call_ofs >> 0) & 0xff;
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 2] = (call_ofs >> 8) & 0xff;
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 3] = (call_seg >> 0) & 0xff;
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 4] = (call_seg >> 8) & 0xff;
		} else {
			// invalid call addr :-(
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 0] = 0x90;	// nop
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 1] = 0x90;	// nop
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 2] = 0x90;	// nop
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 3] = 0x90;	// nop
			mem[DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 4] = 0x90;	// nop
		}
		// do call far (push cs/ip) in old mapping
		CPU_CALL_FAR(DUMMY_TOP >> 4, DUMMY_ALT_PAGE_MAP);
		
		// get old mapping data
#if 0
		for(int i = 0; i < (int)old_entries; i++) {
			int logical  = *(UINT16 *)(mem + (old_map_seg << 4) + old_map_ofs + 4 * i + 0);
			int physical = *(UINT16 *)(mem + (old_map_seg << 4) + old_map_ofs + 4 * i + 2);
			
			if(CPU_AL == 0x01) {
				physical = ((physical << 4) - EMS_TOP) / 0x4000;
			}
//			if(!(physical < 4)) {
//				CPU_AH = 0x8b;
//				return;
//			} else
			if(logical == 0xffff) {
				ems_unmap_page(physical & 3);
			} else if(logical < ems_handles[CPU_DX].pages) {
				ems_map_page(physical & 3, CPU_DX, logical);
			} else {
				CPU_AH = 0x8a;
				return;
			}
		}
#endif
		for(int i = 0; i < 4; i++) {
			handles[i] = ems_pages[i].mapped ? ems_pages[i].handle : 0xffff;
			pages  [i] = ems_pages[i].mapped ? ems_pages[i].page   : 0xffff;
		}
		
		// set new mapping
		for(int i = 0; i < (int)new_entries; i++) {
			int logical  = *(UINT16 *)(mem + (new_map_seg << 4) + new_map_ofs + 4 * i + 0);
			int physical = *(UINT16 *)(mem + (new_map_seg << 4) + new_map_ofs + 4 * i + 2);
			
			if(CPU_AL == 0x01) {
				physical = ((physical << 4) - EMS_TOP) / 0x4000;
			}
//			if(!(physical < 4)) {
//				CPU_AH = 0x8b;
//				return;
//			} else
			if(logical == 0xffff) {
				ems_unmap_page(physical & 3);
			} else if(logical < ems_handles[CPU_DX].pages) {
				ems_map_page(physical & 3, CPU_DX, logical);
			} else {
				CPU_AH = 0x8a;
				return;
			}
		}
		
		// push old mapping data in new mapping
		for(int i = 0; i < 4; i++) {
			CPU_PUSH(handles[i]);
			CPU_PUSH(pages  [i]);
		}
		CPU_AH = 0x00;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_57h_tmp()
{
	UINT32 copy_length = *(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x00);
	UINT8  src_type    = *(UINT8  *)(mem + CPU_DS_BASE + CPU_SI + 0x04);
	UINT16 src_handle  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x05);
	UINT16 src_ofs     = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x07);
	UINT16 src_seg     = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x09);
	UINT8  dest_type   = *(UINT8  *)(mem + CPU_DS_BASE + CPU_SI + 0x0b);
	UINT16 dest_handle = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x0c);
	UINT16 dest_ofs    = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x0e);
	UINT16 dest_seg    = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x10);
	
	UINT8 *src_buffer = NULL, *dest_buffer = NULL;
	UINT32 src_addr, dest_addr;
	UINT32 src_addr_max, dest_addr_max;
	
	if(src_type == 0) {
		src_buffer = mem;
		src_addr = (src_seg << 4) + src_ofs;
		src_addr_max = MAX_MEM;
	} else {
		if(!(src_handle >= 1 && src_handle <= MAX_EMS_HANDLES && ems_handles[src_handle].allocated)) {
			CPU_AH = 0x83;
			return;
		} else if(!(src_seg < ems_handles[src_handle].pages)) {
			CPU_AH = 0x8a;
			return;
		}
		if(ems_handles[src_handle].buffer != NULL) {
			src_buffer = ems_handles[src_handle].buffer + 0x4000 * src_seg;
		}
		src_addr = src_ofs;
		src_addr_max = 0x4000 * (ems_handles[src_handle].pages - src_seg);
	}
	if(dest_type == 0) {
		dest_buffer = mem;
		dest_addr = (dest_seg << 4) + dest_ofs;
		dest_addr_max = MAX_MEM;
	} else {
		if(!(dest_handle >= 1 && dest_handle <= MAX_EMS_HANDLES && ems_handles[dest_handle].allocated)) {
			CPU_AH = 0x83;
			return;
		} else if(!(dest_seg < ems_handles[dest_handle].pages)) {
			CPU_AH = 0x8a;
			return;
		}
		if(ems_handles[dest_handle].buffer != NULL) {
			dest_buffer = ems_handles[dest_handle].buffer + 0x4000 * dest_seg;
		}
		dest_addr = dest_ofs;
		dest_addr_max = 0x4000 * (ems_handles[dest_handle].pages - dest_seg);
	}
	if(src_buffer != NULL && dest_buffer != NULL) {
		for(int i = 0; i < copy_length; i++) {
			if(src_addr < src_addr_max && dest_addr < dest_addr_max) {
				if(CPU_AL == 0x00) {
					dest_buffer[dest_addr++] = src_buffer[src_addr++];
				} else if(CPU_AL == 0x01) {
					UINT8 tmp = dest_buffer[dest_addr];
					dest_buffer[dest_addr++] = src_buffer[src_addr];
					src_buffer[src_addr++] = tmp;
				}
			} else {
				CPU_AH = 0x93;
				return;
			}
		}
		CPU_AH = 0x00;
	} else {
		CPU_AH = 0x80;
	}
}

inline void msdos_int_67h_57h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00 || CPU_AL == 0x01) {
		struct {
			UINT16 handle;
			UINT16 page;
			bool mapped;
		} tmp_pages[4];
		
		// unmap pages to copy memory data to EMS buffer
		for(int i = 0; i < 4; i++) {
			tmp_pages[i].handle = ems_pages[i].handle;
			tmp_pages[i].page   = ems_pages[i].page;
			tmp_pages[i].mapped = ems_pages[i].mapped;
			ems_unmap_page(i);
		}
		
		// run move/exchange operation
		msdos_int_67h_57h_tmp();
		
		// restore unmapped pages
		for(int i = 0; i < 4; i++) {
			if(tmp_pages[i].mapped) {
				ems_map_page(i, tmp_pages[i].handle, tmp_pages[i].page);
			}
		}
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_58h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00) {
		for(int i = 0; i < 4; i++) {
			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * i + 0) = (EMS_TOP + 0x4000 * i) >> 4;
			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * i + 2) = i;
		}
		CPU_AH = 0x00;
		CPU_CX = 4;
	} else if(CPU_AL == 0x01) {
		CPU_AH = 0x00;
		CPU_CX = 4;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_59h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00) {
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 0) = 1024;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 2) = 0;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4) = 4 * 4;
		*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 6) = 0;
		CPU_AH = 0x00;
//		CPU_AH = 0xa4; // access denied by operating system
	} else if(CPU_AL == 0x01) {
		CPU_AH = 0x00;
		CPU_BX = free_ems_pages;
		CPU_DX = MAX_EMS_PAGES;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_5ah()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_BX > MAX_EMS_PAGES) {
		CPU_AH = 0x87;
	} else if(CPU_BX > free_ems_pages) {
		CPU_AH = 0x88;
//	} else if(CPU_BX == 0) {
//		CPU_AH = 0x89;
	} else if(CPU_AL == 0x00 || CPU_AL == 0x01) {
		for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
			if(!ems_handles[i].allocated) {
				ems_allocate_pages(i, CPU_BX);
				CPU_AH = 0x00;
				CPU_DX = i;
				return;
			}
		}
		CPU_AH = 0x85;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_5bh()
{
	static UINT16 stored_es = 0x0000;
	static UINT16 stored_di = 0x0000;
	
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00) {
		if(!(stored_es == 0 && stored_di == 0)) {
			for(int i = 0; i < 4; i++) {
				*(UINT16 *)(mem + (stored_es << 4) + stored_di + 4 * i + 0) = ems_pages[i].mapped ? ems_pages[i].handle : 0xffff;
				*(UINT16 *)(mem + (stored_es << 4) + stored_di + 4 * i + 2) = ems_pages[i].mapped ? ems_pages[i].page   : 0xffff;
			}
		}
		CPU_BL = 0x00;
		CPU_LOAD_SREG(CPU_ES_INDEX, stored_es);
		CPU_DI = stored_di;
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x01) {
		if(CPU_BL == 0x00) {
			if(!(CPU_ES == 0 && CPU_DI == 0)) {
				for(int i = 0; i < 4; i++) {
					UINT16 handle = *(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * i + 0);
					UINT16 page   = *(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + 4 * i + 2);
					
					if(handle >= 1 && handle <= MAX_EMS_HANDLES && ems_handles[handle].allocated && page < ems_handles[handle].pages) {
						ems_map_page(i, handle, page);
					} else {
						ems_unmap_page(i);
					}
				}
			}
			stored_es = CPU_ES;
			stored_di = CPU_DI;
			CPU_AH = 0x00;
		} else {
			CPU_AH = 0x9c;
		}
	} else if(CPU_AL == 0x02) {
		CPU_DX = 4 * 4;
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x03) {
		CPU_BL = 0x00; // not supported
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x04) {
		if(CPU_BL == 0x00) {
			CPU_AH = 0x00;
		} else {
			CPU_AH = 0x9c;
		}
	} else if(CPU_AL == 0x05) {
		CPU_BL = 0x00; // not supported
		CPU_AH = 0x00;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_5dh()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00 || CPU_AL == 0x01 || CPU_AL == 0x02) {
		CPU_AH = 0xa4; // operating system denied access
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

inline void msdos_int_67h_70h()
{
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00) {
		CPU_AL = 0x00;
		CPU_AH = 0x00;
	} else if(CPU_AL == 0x01) {
		CPU_AL = 0x00;
//		CPU_AH = (CPU_BL == 0x00) ? 0x00 : 0x80;
		CPU_AH = 0x00;
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
}

#if defined(SUPPORT_VCPI)
// The physical address of a linear address under the page tables at cr3
// (two levels, 4 KB pages or 4 MB pages with PSE); false when it is not
// present or not in the emulated memory.  A VCPI client hands over the
// linear base of its GDT in its own address space: HDPMI keeps it at
// FF80xxxxh, which only its page tables map.
static bool msdos_vcpi_linear_to_physical(UINT32 cr3, UINT32 linear, UINT32 size, UINT32 *physical)
{
	UINT32 addr = linear;
	if(cr3 != 0) {
		UINT32 pde_addr = (cr3 & 0xfffff000) + ((linear >> 22) << 2);
		if(pde_addr > MAX_MEM - 4) {
			return(false);
		}
		UINT32 pde = *(UINT32 *)(mem + pde_addr);
		if(!(pde & 0x01)) {
			return(false);
		}
		if(pde & 0x80) {
			addr = (pde & 0xffc00000) | (linear & 0x003fffff);
		} else {
			UINT32 pte_addr = (pde & 0xfffff000) + (((linear >> 12) & 0x3ff) << 2);
			if(pte_addr > MAX_MEM - 4) {
				return(false);
			}
			UINT32 pte = *(UINT32 *)(mem + pte_addr);
			if(!(pte & 0x01)) {
				return(false);
			}
			addr = (pte & 0xfffff000) | (linear & 0x00000fff);
		}
	}
	if(addr > MAX_MEM - size) {
		return(false);
	}
	*physical = addr;
	return(true);
}
#endif

inline void msdos_int_67h_deh()
{
#if defined(SUPPORT_VCPI)
	// from DOSBox INT67_Handler(void) in inst/ems.cpp
	if(!support_ems) {
		CPU_AH = 0x84;
	} else if(CPU_AL == 0x00) {
		CPU_AH = 0x00;
		CPU_BX = 0x0100;
	} else if(CPU_AL == 0x01) {
		CPU_AH = 0x00;
		// from DOSBox
//		for(int ct = 0; ct < 0xff; ct++) {
		for(int ct = 0; ct < 0x100; ct++) {
			*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + ct * 4 + 0x00) = 0x67;		// access bits
			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + ct * 4 + 0x01) = ct * 0x10;	// mapping
			*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + ct * 4 + 0x03) = 0x00;
		}
//		for(int ct = 0xff; ct < 0x100; ct++) {
//			*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + ct * 4 + 0x00) = 0x67;		// access bits
//			*(UINT16 *)(mem + CPU_ES_BASE + CPU_DI + ct * 4 + 0x01) = (ct - 0xff) * 0x10 + 0x1100;	// mapping
//			*(UINT8  *)(mem + CPU_ES_BASE + CPU_DI + ct * 4 + 0x03) = 0x00;
//		}
		CPU_DI += 0x400;		// advance pointer by 0x100*4
		
		// Set up three descriptor table entries
//		UINT32 cbseg_low  = (DUMMY_TOP & 0x00ffff) << 16;
//		UINT32 cbseg_high = (DUMMY_TOP & 0x1f0000) >> 16;
		// Descriptor 1 (code segment, callback segment)
		*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x00) = 0x0000ffff + ((IRET_TOP & 0xffff) << 16);
		*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x04) = 0x00409a00 + ((IRET_TOP >> 16) & 0xff);
		// Descriptor 2 (data segment, full access)
		*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x08) = 0x0000ffff;
		*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x0c) = 0x0000920f;
		// Descriptor 3 (full access)
		*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x10) = 0x0000ffff;
		*(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x14) = 0x0000920f;
		// Offset in code segment of protected mode entry point
		CPU_EBX = IRET_SIZE + 5 * 128;
	} else if(CPU_AL == 0x02) {
		CPU_AH = 0x00;
		CPU_EDX = (MAX_MEM - 1) & 0xfffff000;
	} else if(CPU_AL == 0x03) {
		CPU_AH = 0x00;
		CPU_EDX = 0;
		for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL; emb_handle = emb_handle->next) {
			if(emb_handle->handle == 0) {
				CPU_EDX += emb_handle->size_kb;
			}
		}
		CPU_EDX /= 4;
	} else if(CPU_AL == 0x04) {
		emb_handle_t *emb_handle = msdos_xms_alloc_emb_handle(4);
		if(emb_handle != NULL) {
			CPU_AH = 0x00;
			CPU_EDX = emb_handle->address;
			emb_handle->handle = msdos_xms_get_unused_emb_handle_id();
		}
	} else if(CPU_AL == 0x05) {
		for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL; emb_handle = emb_handle->next) {
			if(emb_handle->handle != 0 && emb_handle->address == CPU_EDX) {
				CPU_AH = 0x00;
				msdos_xms_free_emb_handle(emb_handle);
				break;
			}
		}
	} else if(CPU_AL == 0x06) {
		CPU_AH = 0x00;
		CPU_EDX = CPU_CX << 12;
	} else if(CPU_AL == 0x07) {
		CPU_AH = 0x00;
		CPU_EBX = CPU_CR0;
	} else if(CPU_AL == 0x08) {
		CPU_AH = 0x00;
		*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 0) = CPU_DR(0);
		*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 1) = CPU_DR(1);
		*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 2) = CPU_DR(2);
		*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 3) = CPU_DR(3);
		*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 6) = CPU_DR(6);
		*(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 7) = CPU_DR(7);
	} else if(CPU_AL == 0x09) {
		CPU_AH = 0x00;
		CPU_DR(0) = *(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 0);
		CPU_DR(1) = *(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 1);
		CPU_DR(2) = *(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 2);
		CPU_DR(3) = *(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 3);
		CPU_DR(6) = *(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 6);
		CPU_DR(7) = *(UINT32 *)(mem + CPU_ES_BASE + CPU_DI + 4 * 7);
	} else if(CPU_AL == 0x0a) {
		CPU_AH = 0x00;
		CPU_BX = pic[0].icw2;
		CPU_CX = pic[1].icw2;
	} else if(CPU_AL == 0x0b) {
		CPU_AH = 0x00;  // this is just a notification
//		pic[0].icw2 = CPU_BL;
//		pic[1].icw2 = CPU_CL;
	} else if(CPU_AL == 0x0c) {
		if(!CPU_STAT_PM || CPU_STAT_VM86) {
			// from DOSBox
			CPU_SET_I_FLAG(0);
			CPU_SET_CPL(0);

			// Read data from ESI (linear address)
			UINT32 new_cr3      = *(UINT32 *)(mem + CPU_ESI + 0x00);
			UINT32 new_gdt_addr = *(UINT32 *)(mem + CPU_ESI + 0x04);
			UINT32 new_idt_addr = *(UINT32 *)(mem + CPU_ESI + 0x08);
			UINT16 new_ldt      = *(UINT16 *)(mem + CPU_ESI + 0x0c);
			UINT16 new_tr       = *(UINT16 *)(mem + CPU_ESI + 0x0e);
			UINT32 new_eip      = *(UINT32 *)(mem + CPU_ESI + 0x10);
			UINT16 new_cs       = *(UINT16 *)(mem + CPU_ESI + 0x14);

			// Get GDT and IDT entries
			UINT16 new_gdt_limit = *(UINT16 *)(mem + new_gdt_addr + 0);
			UINT32 new_gdt_base  = *(UINT32 *)(mem + new_gdt_addr + 2);
			UINT16 new_idt_limit = *(UINT16 *)(mem + new_idt_addr + 0);
			UINT32 new_idt_base  = *(UINT32 *)(mem + new_idt_addr + 2);

			// Switch to protected mode, paging enabled if necessary
			UINT32 new_cr0 = CPU_CR0 | CPU_CR0_PE;
			if(new_cr3 != 0) {
				new_cr0 |= CPU_CR0_PG;
			}
			CPU_SET_CR0(new_cr0);
			CPU_SET_CR3(new_cr3);

			// clear the busy bit of the TSS descriptor, which is in the
			// client's linear address space (its new cr3), not at mem + base
			UINT32 tss_desc;
			if(msdos_vcpi_linear_to_physical(new_cr3, new_gdt_base + (new_tr & 0xfff8) + 5, 1, &tss_desc)) {
				*(UINT8 *)(mem + tss_desc) &= 0xfd;
			}

			// Load tables and initialize segment registers
			CPU_GDTR_LIMIT = new_gdt_limit;
			CPU_GDTR_BASE  = new_gdt_base;
			CPU_IDTR_LIMIT = new_idt_limit;
			CPU_IDTR_BASE  = new_idt_base;

			CPU_LOAD_LDTR(new_ldt);
			CPU_LOAD_TR(new_tr);

			CPU_LOAD_SREG(CPU_DS_INDEX, 0x0000);
			CPU_LOAD_SREG(CPU_ES_INDEX, 0x0000);
			CPU_LOAD_SREG(CPU_FS_INDEX, 0x0000);
			CPU_LOAD_SREG(CPU_GS_INDEX, 0x0000);

			CPU_A20_LINE(1);

			/* Switch to protected mode */
			CPU_SET_VM_FLAG(0);
			CPU_SET_NT_FLAG(0);
			CPU_SET_IOP_FLAG(3);

			CPU_JMP_FAR(new_cs, new_eip);
		} else {
			// just cheat and switch to real mode instead of v86 mode
			// otherwise a GDT and IDT would need to be set up
			// hopefully most VCPI programs are okay with that
			UINT32 stack = CPU_TRANS_PAGING_ADDR(CPU_SS_BASE + CPU_ESP + 8);
			UINT32 new_cr0 = CPU_CR0 & 0x7ffffffe;

			CPU_SET_CR0(new_cr0);

			UINT32 *stkptr = (UINT32 *)(mem + stack);

			stkptr[2] &= ~(0x200);
			CPU_ESP = stkptr[3];
			CPU_LOAD_SREG(CPU_SS_INDEX, stkptr[4]);
			CPU_LOAD_SREG(CPU_ES_INDEX, stkptr[5]);
			CPU_LOAD_SREG(CPU_DS_INDEX, stkptr[6]);
			CPU_LOAD_SREG(CPU_FS_INDEX, stkptr[7]);
			CPU_LOAD_SREG(CPU_GS_INDEX, stkptr[8]);

			CPU_SET_CPL(0);
			CPU_SET_VM_FLAG(0);
			CPU_SET_IOP_FLAG(0);

			CPU_IDTR_LIMIT = 0x0400;
			CPU_IDTR_BASE  = 0x00000000;

			CPU_JMP_FAR(stkptr[1], stkptr[0]);
		}
	} else {
		unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_AH = 0x8f;
	}
#else
	CPU_AH = 0x84;
#endif
}

inline void atok_int_6fh_01h()
{
	set_ime_open_status(TRUE);
//	set_ime_conversion_mode(IME_CMODE_NATIVE | IME_CMODE_FULLSHAPE | IME_CMODE_ROMAN);
}

inline void atok_int_6fh_02h()
{
	set_ime_open_status(TRUE);
//	set_ime_conversion_mode(IME_CMODE_NATIVE | IME_CMODE_FULLSHAPE);
}

inline void atok_int_6fh_03h()
{
	set_ime_open_status(TRUE);
//	set_ime_conversion_mode(IME_CMODE_ALPHANUMERIC);
}

inline void atok_int_6fh_04h()
{
	set_ime_open_status(TRUE);
//	set_ime_conversion_mode(IME_CMODE_SYMBOL);
}

inline void atok_int_6fh_05h()
{
	set_ime_open_status(TRUE);
//	set_ime_conversion_mode(IME_CMODE_CHARCODE);
}

inline void atok_int_6fh_0bh()
{
	set_ime_open_status(FALSE);
//	set_ime_conversion_mode(IME_CMODE_ALPHANUMERIC);
}

inline void atok_int_6fh_66h()
{
	if(get_ime_open_status()) {
#if 0
		DWORD dwConv = get_ime_conversion_mode();
		if(dwConv & IME_CMODE_CHARCODE) {
			CPU_AL = 0x05;
		} else if(dwConv & IME_CMODE_SYMBOL) {
			CPU_AL = 0x04;
		} else if(!(dwConv & IME_CMODE_FULLSHAPE)) {
			CPU_AL = 0x03;
		} else if(!(dwConv & IME_CMODE_ROMAN)) {
			CPU_AL = 0x02;
		} else {
			CPU_AL = 0x01;
		}
#else
		CPU_AL = 0x01; // mode = "‚ ˜A‚qŠ¿"
#endif
	} else {
		CPU_AL = 0x00;
	}
}

#ifdef SUPPORT_XMS

void msdos_xms_init()
{
	if((emb_handle_top = (emb_handle_t *)calloc(1, sizeof(emb_handle_t))) != NULL) {
		emb_handle_top->address = EMB_TOP;
		emb_handle_top->size_kb = (EMB_END - EMB_TOP) >> 10;
	}
	xms_a20_local_enb_count = 0;
}

void msdos_xms_finish()
{
	msdos_xms_release();
}

void msdos_xms_release()
{
	for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL;) {
		emb_handle_t *next_handle = emb_handle->next;
		free(emb_handle);
		emb_handle = next_handle;
	}
}

emb_handle_t *msdos_xms_get_emb_handle(int handle)
{
	if(handle != 0) {
		for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL; emb_handle = emb_handle->next) {
			if(emb_handle->handle == handle) {
				return(emb_handle);
			}
		}
	}
	return(NULL);
}

int msdos_xms_get_unused_emb_handle_id()
{
	for(int handle = 1;; handle++) {
		if(msdos_xms_get_emb_handle(handle) == NULL) {
			return(handle);
		}
	}
	return(0);
}

int msdos_xms_get_unused_emb_handle_count()
{
	int count = 64; //255;
	
	for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL; emb_handle = emb_handle->next) {
		if(emb_handle->handle != 0) {
			if(--count == 1) {
				break;
			}
		}
	}
	return(count);
}

void msdos_xms_split_emb_handle(emb_handle_t *emb_handle, int size_kb)
{
	if(emb_handle->size_kb > size_kb) {
		emb_handle_t *new_handle = (emb_handle_t *)calloc(1, sizeof(emb_handle_t));
		
		if(new_handle != NULL) {
			new_handle->address = emb_handle->address + size_kb * 1024;
			new_handle->size_kb = emb_handle->size_kb - size_kb;
			emb_handle->size_kb = size_kb;
			
			new_handle->prev = emb_handle;
			new_handle->next = emb_handle->next;
			if(emb_handle->next != NULL) {
				emb_handle->next->prev = new_handle;
			}
		}
		emb_handle->next = new_handle;
	}
}

void msdos_xms_combine_emb_handles(emb_handle_t *emb_handle)
{
	emb_handle_t *next_handle = emb_handle->next;
	
	if(next_handle != NULL) {
		emb_handle->size_kb += next_handle->size_kb;
		
		if(next_handle->next != NULL) {
			next_handle->next->prev = emb_handle;
		}
		emb_handle->next = next_handle->next;
		free(next_handle);
	}
}

emb_handle_t *msdos_xms_alloc_emb_handle(int size_kb)
{
	emb_handle_t *target_handle = NULL;
	
	for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL; emb_handle = emb_handle->next) {
		if(emb_handle->handle == 0 && emb_handle->size_kb >= size_kb) {
			if(target_handle == NULL || target_handle->size_kb > emb_handle->size_kb) {
				target_handle = emb_handle;
			}
		}
	}
	if(target_handle != NULL) {
		if(target_handle->size_kb > size_kb) {
			msdos_xms_split_emb_handle(target_handle, size_kb);
		}
//		target_handle->handle = msdos_xms_get_unused_emb_handle_id();
		return(target_handle);
	}
	return(NULL);
}

void msdos_xms_free_emb_handle(emb_handle_t *emb_handle)
{
	emb_handle_t *prev_handle = emb_handle->prev;
	emb_handle_t *next_handle = emb_handle->next;
	
	if(prev_handle != NULL && prev_handle->handle == 0) {
		msdos_xms_combine_emb_handles(prev_handle);
		emb_handle = prev_handle;
	}
	if(next_handle != NULL && next_handle->handle == 0) {
		msdos_xms_combine_emb_handles(emb_handle);
	}
	emb_handle->handle = 0;
}

inline void msdos_call_xms_00h()
{
#if defined(HAS_I386)
	CPU_AX = 0x0300; // V3.00 (XMS Version)
	CPU_BX = 0x0395; // V3.95 (Driver Revision in BCD)
//	CPU_BX = 0x035f; // V3.95 (Driver Revision)
#else
	CPU_AX = 0x0200; // V2.00 (XMS Version)
	CPU_BX = 0x0270; // V2.70 (Driver Revision)
#endif
//	CPU_DX = 0x0000; // HMA does not exist
	CPU_DX = 0x0001; // HMA does exist
}

inline void msdos_call_xms_01h()
{
	if(CPU_AL == 0x40) {
		// HIMEM.SYS will fail function 01h with error code 91h if AL=40h and
		// DX=KB free extended memory returned by last call of function 08h
		CPU_AX = 0x0000;
		CPU_BL = 0x91;
		CPU_DX = xms_dx_after_call_08h;
	} else if(memcmp(mem + 0x100003, "VDISK", 5) == 0) {
		CPU_AX = 0x0000;
		CPU_BL = 0x81; // Vdisk was detected
#ifdef SUPPORT_HMA
	} else if(is_hma_used_by_int_2fh) {
		CPU_AX = 0x0000;
		CPU_BL = 0x90; // HMA does not exist or is not managed by XMS provider
	} else if(is_hma_used_by_xms) {
		CPU_AX = 0x0000;
		CPU_BL = 0x91; // HMA is already in use
	} else {
		CPU_AX = 0x0001;
		is_hma_used_by_xms = true;
#else
	} else {
		CPU_AX = 0x0000;
		CPU_BL = 0x91; // HMA is already in use
#endif
	}
}

inline void msdos_call_xms_02h()
{
	if(memcmp(mem + 0x100003, "VDISK", 5) == 0) {
		CPU_AX = 0x0000;
		CPU_BL = 0x81; // Vdisk was detected
#ifdef SUPPORT_HMA
	} else if(is_hma_used_by_int_2fh) {
		CPU_AX = 0x0000;
		CPU_BL = 0x90; // HMA does not exist or is not managed by XMS provider
	} else if(!is_hma_used_by_xms) {
		CPU_AX = 0x0000;
		CPU_BL = 0x93; // HMA is not allocated
	} else {
		CPU_AX = 0x0001;
		is_hma_used_by_xms = false;
		// restore first free MCB in HMA
		msdos_hma_mcb_create(0x10, 0, 0xffe0, 0);
#else
	} else {
		CPU_AX = 0x0000;
		CPU_BL = 0x91; // HMA is already in use
#endif
	}
}

inline void msdos_call_xms_03h()
{
	CPU_A20_LINE(1);
	CPU_AX = 0x0001;
	CPU_BL = 0x00;
}

inline void msdos_call_xms_04h()
{
	CPU_A20_LINE(0);
	CPU_AX = 0x0001;
	CPU_BL = 0x00;
}

inline void msdos_call_xms_05h()
{
	CPU_A20_LINE(1);
	CPU_AX = 0x0001;
	CPU_BL = 0x00;
	xms_a20_local_enb_count++;
}

void msdos_call_xms_06h()
{
	if(xms_a20_local_enb_count > 0) {
		if(--xms_a20_local_enb_count == 0) {
			CPU_A20_LINE(0);
			CPU_AX = 0x0001;
			CPU_BL = 0x00;
		} else {
			CPU_AX = 0x0000;
			CPU_BL = 0x94;
		}
	} else {
		CPU_A20_LINE(0);
		CPU_AX = 0x0001;
		CPU_BL = 0x00;
	}
}

inline void msdos_call_xms_07h()
{
	CPU_AX = (CPU_ADRSMASK >> 20) & 1;
	CPU_BL = 0x00;
}

inline void msdos_call_xms_08h()
{
	UINT32 eax = 0, edx = 0;
	
	for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL; emb_handle = emb_handle->next) {
		if(emb_handle->handle == 0) {
			if(eax < emb_handle->size_kb) {
				eax = emb_handle->size_kb;
			}
			edx += emb_handle->size_kb;
		}
	}
	if(eax > 65535) {
		eax = 65535;
	}
	if(edx > 65535) {
		edx = 65535;
	}
	if(eax == 0 && edx == 0) {
		CPU_BL = 0xa0;
	} else {
		CPU_BL = 0x00;
	}
#if defined(HAS_I386)
	CPU_EAX = eax;
	CPU_EDX = edx;
#else
	CPU_AX = (UINT16)eax;
	CPU_DX = (UINT16)edx;
#endif
	xms_dx_after_call_08h = CPU_DX;
}

void msdos_call_xms_09h(int size_kb)
{
	emb_handle_t *emb_handle = msdos_xms_alloc_emb_handle(size_kb);
	
	if(emb_handle != NULL) {
		emb_handle->handle = msdos_xms_get_unused_emb_handle_id();
		
		CPU_AX = 0x0001;
		CPU_DX = emb_handle->handle;
		CPU_BL = 0x00;
	} else {
		CPU_AX = CPU_DX = 0x0000;
		CPU_BL = 0xa0;
	}
}

inline void msdos_call_xms_09h()
{
	msdos_call_xms_09h(CPU_DX);
}

inline void msdos_call_xms_0ah()
{
	emb_handle_t *emb_handle = msdos_xms_get_emb_handle(CPU_DX);
	
	if(emb_handle == NULL) {
		CPU_AX = 0x0000;
		CPU_BL = 0xa2;
//	} else if(emb_handle->lock > 0) {
//		CPU_AX = 0x0000;
//		CPU_BL = 0xab;
	} else {
		msdos_xms_free_emb_handle(emb_handle);
		
		CPU_AX = 0x0001;
		CPU_BL = 0x00;
	}
}

inline void msdos_call_xms_0bh()
{
	UINT32 copy_length = *(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x00);
	UINT16 src_handle  = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x04);
	UINT32 src_addr    = *(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x06);
	UINT16 dest_handle = *(UINT16 *)(mem + CPU_DS_BASE + CPU_SI + 0x0a);
	UINT32 dest_addr   = *(UINT32 *)(mem + CPU_DS_BASE + CPU_SI + 0x0c);
	
	UINT8 *src_buffer, *dest_buffer;
	UINT32 src_addr_max, dest_addr_max;
	emb_handle_t *emb_handle;
	
	if(src_handle == 0) {
		src_buffer = mem;
		src_addr = (((src_addr >> 16) & 0xffff) << 4) + (src_addr & 0xffff);
		src_addr_max = MAX_MEM;
	} else {
		if((emb_handle = msdos_xms_get_emb_handle(src_handle)) == NULL) {
			CPU_AX = 0x0000;
			CPU_BL = 0xa3;
			return;
		}
		src_buffer = mem + emb_handle->address;
		src_addr_max = emb_handle->size_kb * 1024;
	}
	if(dest_handle == 0) {
		dest_buffer = mem;
		dest_addr = (((dest_addr >> 16) & 0xffff) << 4) + (dest_addr & 0xffff);
		dest_addr_max = MAX_MEM;
	} else {
		if((emb_handle = msdos_xms_get_emb_handle(dest_handle)) == NULL) {
			CPU_AX = 0x0000;
			CPU_BL = 0xa5;
			return;
		}
		dest_buffer = mem + emb_handle->address;
		dest_addr_max = emb_handle->size_kb * 1024;
	}
	for(int i = 0; i < copy_length; i++) {
		if(src_addr < src_addr_max && dest_addr < dest_addr_max) {
			dest_buffer[dest_addr++] = src_buffer[src_addr++];
		} else {
			break;
		}
	}
	CPU_AX = 0x0001;
	CPU_BL = 0x00;
}

inline void msdos_call_xms_0ch()
{
	emb_handle_t *emb_handle = msdos_xms_get_emb_handle(CPU_DX);
	
	if(emb_handle == NULL) {
		CPU_AX = 0x0000;
		CPU_BL = 0xa2;
	} else {
		if(emb_handle->lock < 255) {
			emb_handle->lock++;
		}
		CPU_AX = 0x0001;
		CPU_DX = (emb_handle->address >> 16) & 0xffff;
		CPU_BX = (emb_handle->address      ) & 0xffff;
	}
}

inline void msdos_call_xms_0dh()
{
	emb_handle_t *emb_handle = msdos_xms_get_emb_handle(CPU_DX);
	
	if(emb_handle == NULL) {
		CPU_AX = 0x0000;
		CPU_BL = 0xa2;
	} else if(!(emb_handle->lock > 0)) {
		CPU_AX = 0x0000;
		CPU_BL = 0xaa;
	} else {
		emb_handle->lock--;
		CPU_AX = 0x0001;
		CPU_BL = 0x00;
	}
}

inline void msdos_call_xms_0eh()
{
	emb_handle_t *emb_handle = msdos_xms_get_emb_handle(CPU_DX);
	
	if(emb_handle == NULL) {
		CPU_AX = 0x0000;
		CPU_BL = 0xa2;
	} else {
		CPU_AX = 0x0001;
		CPU_BH = emb_handle->lock;
		CPU_BL = msdos_xms_get_unused_emb_handle_count();
		CPU_DX = emb_handle->size_kb;
	}
}

void msdos_call_xms_0fh(int size_kb)
{
	emb_handle_t *emb_handle = msdos_xms_get_emb_handle(CPU_DX);
	emb_handle_t *new_handle = NULL;
	UINT8 *buffer = NULL;
	
	if(emb_handle == NULL) {
		CPU_AX = 0x0000;
		CPU_BL = 0xa2;
	} else if(emb_handle->lock > 0) {
		CPU_AX = 0x0000;
		CPU_BL = 0xab;
	} else {
		if(emb_handle->size_kb < size_kb) {
			if(emb_handle->next != NULL && emb_handle->next->handle == 0 && (emb_handle->size_kb + emb_handle->next->size_kb) >= size_kb) {
				msdos_xms_combine_emb_handles(emb_handle);
				if(emb_handle->size_kb > size_kb) {
					msdos_xms_split_emb_handle(emb_handle, size_kb);
				}
			} else {
				int old_handle = emb_handle->handle;
				int old_size_kb = emb_handle->size_kb;
				
				if((buffer = (UINT8 *)malloc(old_size_kb * 1024)) == NULL) {
					CPU_AX = 0x0000;
					CPU_BL = 0xa0;
					return;
				}
				if((new_handle = msdos_xms_alloc_emb_handle(size_kb)) == NULL) {
					free(buffer);
					CPU_AX = 0x0000;
					CPU_BL = 0xa0;
					return;
				}
				memcpy(buffer, mem + emb_handle->address, old_size_kb * 1024);
				memcpy(mem + new_handle->address, buffer, old_size_kb * 1024);
				free(buffer);
				msdos_xms_free_emb_handle(emb_handle);
				new_handle->handle = old_handle;
				emb_handle = new_handle;
			}
		} else if(emb_handle->size_kb > size_kb) {
			msdos_xms_split_emb_handle(emb_handle, size_kb);
		}
		if(emb_handle->size_kb != size_kb) {
			CPU_AX = 0x0000;
			CPU_BL = 0xa0;
		} else {
			CPU_AX = 0x0001;
			CPU_BL = 0x00;
		}
	}
}

inline void msdos_call_xms_0fh()
{
	msdos_call_xms_0fh(CPU_BX);
}

inline void msdos_call_xms_10h()
{
	int seg;
	
	if((seg = msdos_mem_alloc(UMB_TOP >> 4, CPU_DX)) != -1) {
		CPU_AX = 0x0001;
		CPU_BX = seg;
	} else {
		CPU_AX = 0x0000;
		CPU_BL = 0xb0;
		CPU_DX = msdos_mem_get_free(UMB_TOP >> 4);
	}
}

inline void msdos_call_xms_11h()
{
	int mcb_seg = CPU_DX - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	
	if(mcb->mz == 'M' || mcb->mz == 'Z') {
		msdos_mem_free(CPU_DX);
		CPU_AX = 0x0001;
		CPU_BL = 0x00;
	} else {
		CPU_AX = 0x0000;
		CPU_BL = 0xb2;
	}
}

inline void msdos_call_xms_12h()
{
	int mcb_seg = CPU_DX - 1;
	mcb_t *mcb = (mcb_t *)(mem + (mcb_seg << 4));
	int max_paragraphs;
	
	if(mcb->mz == 'M' || mcb->mz == 'Z') {
		if(!msdos_mem_realloc(CPU_DX, CPU_BX, &max_paragraphs)) {
			CPU_AX = 0x0001;
			CPU_BL = 0x00;
		} else {
			CPU_AX = 0x0000;
			CPU_BL = 0xb0;
			CPU_DX = max_paragraphs;
		}
	} else {
		CPU_AX = 0x0000;
		CPU_BL = 0xb2;
	}
}

#if defined(HAS_I386)

inline void msdos_call_xms_88h()
{
	CPU_EAX = CPU_EDX = 0x0000;
	
	for(emb_handle_t *emb_handle = emb_handle_top; emb_handle != NULL; emb_handle = emb_handle->next) {
		if(emb_handle->handle == 0) {
			if(CPU_EAX < emb_handle->size_kb) {
				CPU_EAX = emb_handle->size_kb;
			}
			CPU_EDX += emb_handle->size_kb;
		}
	}
	if(CPU_EAX == 0 && CPU_EDX == 0) {
		CPU_BL = 0xa0;
	} else {
		CPU_BL = 0x00;
	}
	CPU_ECX = EMB_END - 1;
}

inline void msdos_call_xms_89h()
{
	msdos_call_xms_09h(CPU_EDX);
}

inline void msdos_call_xms_8eh()
{
	emb_handle_t *emb_handle = msdos_xms_get_emb_handle(CPU_DX);
	
	if(emb_handle == NULL) {
		CPU_AX = 0x0000;
		CPU_BL = 0xa2;
	} else {
		CPU_AX = 0x0001;
		CPU_BH = emb_handle->lock;
		CPU_CX = msdos_xms_get_unused_emb_handle_count();
		CPU_EDX = emb_handle->size_kb;
	}
}

inline void msdos_call_xms_8fh()
{
	msdos_call_xms_0fh(CPU_EBX);
}

#endif
#endif

inline void msdos_vxd_vtd()
{
	static DWORD vm_start_time = 0;
	if(vm_start_time == 0) {
		vm_start_time = timeGetTime();
	}
	switch(CPU_AX) {
	case 0x0000: // Get Version
		CPU_AX = ((UINT16)win_major_version << 8) | win_minor_version;
		break;
	case 0x0100: // Get Current System Time in ms
		{
			DWORD t = timeGetTime();
#if defined(HAS_I386)
			CPU_EDX = 0;
			CPU_EAX = t;
#endif
			CPU_DX = (UINT16)(t >> 16);
			CPU_AX = (UINT16)(t & 0xffff);
		}
		break;
	case 0x0101: // Get Current VM Time in ms
		{
			DWORD t = timeGetTime() - vm_start_time;
#if defined(HAS_I386)
			CPU_EDX = 0;
			CPU_EAX = t;
#endif
			CPU_DX = (UINT16)(t >> 16);
			CPU_AX = (UINT16)(t & 0xffff);
		}
		break;
	default:
		CPU_SET_C_FLAG(1);
		break;
	}
}

inline void msdos_vxd_shell()
{
	switch(CPU_AX) {
	case 0x0000: // Get Version
		CPU_AX = ((UINT16)win_major_version << 8) | win_minor_version;
		break;
	case 0x0003: // Message Box
		{
			const char *caption = (CPU_ES != 0 || CPU_DI != 0) ? (const char *)(mem + CPU_ES_BASE + CPU_DI) : NULL;
			const char *text    = (CPU_DS != 0 || CPU_SI != 0) ? (const char *)(mem + CPU_DS_BASE + CPU_SI) : "";
			UINT uType = CPU_CX;
			if(uType == 0) {
				uType = MB_OK;
			}
			CPU_AX = (UINT16)MessageBoxA(get_console_window_handle(), text, caption, uType);
		}
		break;
	case 0x0004: // Get VM Title
		{
			char title[80] = {0};
			DWORD len = GetConsoleTitleA(title, sizeof(title));
			strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), title);
			CPU_CX = (UINT16)len;
		}
		break;
	case 0x0005: // Set VM Title
		{
			const char *title = (const char *)(mem + CPU_ES_BASE + CPU_DI);
			MySetConsoleTitleA(title);
		}
		break;
	default:
		CPU_SET_C_FLAG(1);
		break;
	}
}

UINT16 msdos_get_equipment()
{
	static UINT16 equip = 0;
	
	if(equip == 0) {
#ifdef SUPPORT_FPU
		equip |= (1 << 1);	// 80x87 coprocessor installed
#endif
		equip |= (1 << 2);	// pointing device installed (PS/2)
		equip |= (2 << 4);	// initial video mode (80x25 color)
//		equip |= (1 << 8);	// 0 if DMA installed
		equip |= (2 << 9);	// number of serial ports
		equip |= (3 << 14);	// number of printer ports (NOTE: this number is 3 on Windows 98 SE though only LPT1 exists)
		
		// check only A: and B: if it is floppy drive
		int n = 0;
		for(int i = 0; i < 2; i++) {
			if(msdos_is_valid_drive(i) && msdos_is_removable_drive(i)) {
				n++;
			}
		}
		if(n != 0) {
			equip |= (1 << 0);	// floppy disk(s) installed
			n--;
			equip |= (n << 6);	// number of floppies installed less 1
		}
//		if(joyGetNumDevs() != 0) {
//			equip |= (1 << 12);	// game port installed
//		}
	}
	return(equip);
}

int msdos_get_total_hard_drives()
{
	int num = 0;
	for(int i = 2; i < 26; i++) {
		if(MyGetDriveType(i) == DRIVE_FIXED) {
			num++;
		}
	}
	return(num);
}

inline void msdos_inc_indos()
{
	if(((sda_t *)(mem + SDA_TOP))->indos_flag != 0xff) {
		((sda_t *)(mem + SDA_TOP))->indos_flag++;
	}
}

inline void msdos_dec_indos()
{
	if(((sda_t *)(mem + SDA_TOP))->indos_flag != 0) {
		((sda_t *)(mem + SDA_TOP))->indos_flag--;
	}
}

void msdos_syscall(unsigned num)
{
	UINT16 key_buffer_head = 0;
	UINT8 reg_ah, reg_al;
	
#ifdef ENABLE_DEBUG_SYSCALL
	if(fp_debug_log != NULL) {
		if(num == 0x08 || num == 0x1c) {
			// don't log the timer interrupts
//			fprintf(fp_debug_log, "int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		} else if(num == 0x30) {
			// dummy interrupt for call 0005h (call near)
			fprintf(fp_debug_log, "call 0005h (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X) %04X:%04X\n", CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES, CPU_CS, CPU_EIP);
		} else if(num == 0x42) {
			// dummy interrupt for EMS (int 67h)
			fprintf(fp_debug_log, "int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X) %04X:%04X\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES, CPU_CS, CPU_EIP);
		} else if(num == 0x43) {
			// dummy interrupt for XMS (call far)
			fprintf(fp_debug_log, "call XMS (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X) %04X:%04X\n", CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES, CPU_CS, CPU_EIP);
		} else if(num == 0x4c) {
			// dummy interrupt for ATOK5 (int 6Fh)
			fprintf(fp_debug_log, "int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X) %04X:%04X\n", 0x6f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES, CPU_CS, CPU_EIP);
		} else if(num == 0x40 || (num >= 0x44 && num <= 0x46)) {
			// dummy interrupt
		} else {
			fprintf(fp_debug_log, "int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X) %04X:%04X\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES, CPU_CS, CPU_EIP);
		}
	}
#endif
	// update cursor position
	if(cursor_moved) {
		pcbios_update_cursor_position();
		cursor_moved = false;
		cursor_moved_no_idle = true;
	}
	// this is called from dummy loop to wait until a serive that waits input is done
	if(!(use_service_thread && in_service)) {
		ctrl_break_detected = ctrl_c_detected = false;
	}
	
	switch(num) {
	case 0x00:
		try {
			msdos_process_terminate(current_psp, (retval & 0xff) | 0x200, 1);
			error("division by zero\n");
		} catch(...) {
			fatalerror("division by zero detected, and failed to terminate current process\n");
		}
		break;
	case 0x04:
		try {
			msdos_process_terminate(current_psp, (retval & 0xff) | 0x200, 1);
			error("overflow\n");
		} catch(...) {
			fatalerror("overflow detected, and failed to terminate current process\n");
		}
		break;
	case 0x06:
		try {
			UINT8 *opcode = mem + CPU_TRANS_CODE_ADDR(CPU_CS, CPU_EIP);
			if(opcode[0] == 0xc4 && opcode[1] == 0xc4) {
#ifdef ENABLE_DEBUG_SYSCALL
				if(fp_debug_log != NULL) {
					fprintf(fp_debug_log, "BOP C4h C4h %02Xh %02Xh\n", opcode[2], opcode[3]);
				}
#endif
				bop_req(opcode);
				break;
			}
		} catch(...) {
		}
		// NOTE: ish.com has illegal instruction...
		if(!ignore_illegal_insn) {
			try {
				msdos_process_terminate(current_psp, (retval & 0xff) | 0x200, 1);
				error("illegal instruction\n");
			} catch(...) {
				fatalerror("illegal instruction detected, and failed to terminate current process\n");
			}
		} else {
#if defined(HAS_I386)
			CPU_SET_EIP(msdos_int6h_eip);
#elif defined(HAS_I286)
			CPU_SET_PC(msdos_int6h_pc);
#else
			// 8086/80186 ignore an invalid opcode
#endif
		}
		break;
	case 0x09:
		enter_key_buf_lock();
		if(kbc_buffer != NULL && !kbc_buffer->empty()) {
			if(!pcbios_is_key_buffer_full()) {
				// keyboard data is read by PC BIOS and pushed into key buffer
				int key_data = kbc_buffer->read();
				if(!((key_data >> 16) & 0x80)) {
					pcbios_set_key_buffer((UINT8)(key_data & 0xff), (UINT8)((key_data >> 8) & 0xff));
				}
				kbd_read_data(); // clear OUTBF
				key_port_read = false;
			}
		}
		leave_key_buf_lock();
		// ctrl-break is pressed
		if(raise_int_1bh) {
			CPU_SOFT_INTERRUPT(0x1b);
			raise_int_1bh = false;
		}
	case 0x08:
//		pcbios_irq0(); // this causes too slow emulation...
	case 0x0b:
	case 0x0c:
	case 0x0d:
	case 0x0e:
	case 0x0f:
		// EOI
		pic[0].isr &= ~(1 << (num - 0x08));
		pic_update();
		break;
	case 0x10:
		// PC BIOS - Video
		if(!restore_console_size) {
			change_console_size(scr_width, scr_height);
		}
		CPU_SET_C_FLAG(0);
		switch(CPU_AH) {
		case 0x00: pcbios_int_10h_00h(); break;
		case 0x01: pcbios_int_10h_01h(); break;
		case 0x02: pcbios_int_10h_02h(); break;
		case 0x03: pcbios_int_10h_03h(); break;
		case 0x05: pcbios_int_10h_05h(); break;
		case 0x06: pcbios_int_10h_06h(); break;
		case 0x07: pcbios_int_10h_07h(); break;
		case 0x08: pcbios_int_10h_08h(); break;
		case 0x09: pcbios_int_10h_09h(); break;
		case 0x0a: pcbios_int_10h_0ah(); break;
		case 0x0b: break;
		case 0x0c: pcbios_int_10h_0ch(); break;
		case 0x0d: pcbios_int_10h_0dh(); break;
		case 0x0e: pcbios_int_10h_0eh(); break;
		case 0x0f: pcbios_int_10h_0fh(); break;
		case 0x10: pcbios_int_10h_10h(); break;
		case 0x11: pcbios_int_10h_11h(); break;
		case 0x12: pcbios_int_10h_12h(); break;
		case 0x13: pcbios_int_10h_13h(); break;
		case 0x18: pcbios_int_10h_18h(); break;
		case 0x1a: pcbios_int_10h_1ah(); break;
		case 0x1b: pcbios_int_10h_1bh(); break;
		case 0x1c: CPU_AL = 0x00; break; // save/restore video state is not supported
		case 0x1d: pcbios_int_10h_1dh(); break;
		case 0x1e: CPU_AL = 0x00; break; // flat-panel functions are not supported
		case 0x1f: CPU_AL = 0x00; break; // XGA functions are not supported
		case 0x4f: pcbios_int_10h_4fh(); break;
		case 0x50: pcbios_int_10h_50h(); break;
//		case 0x52: pcbios_int_10h_52h(); break;
		case 0x6f: break;
		case 0x80: CPU_SET_C_FLAG(1); break; // unknown
		case 0x81: CPU_SET_C_FLAG(1); break; // unknown
		case 0x82: pcbios_int_10h_82h(); break;
		case 0x83: pcbios_int_10h_83h(); break;
		case 0x85: pcbios_int_10h_85h(); break;
		case 0x8b: break;
		case 0x8c: CPU_SET_C_FLAG(1); break; // unknown
		case 0x8d: CPU_SET_C_FLAG(1); break; // unknown
		case 0x8e: CPU_SET_C_FLAG(1); break; // unknown
		case 0x90: pcbios_int_10h_90h(); break;
		case 0x91: pcbios_int_10h_91h(); break;
		case 0x92: break;
		case 0x93: break;
		case 0xef: pcbios_int_10h_efh(); break;
		case 0xf0: pcbios_int_10h_f0h(); break;
		case 0xf1: pcbios_int_10h_f1h(); break;
		case 0xf2: pcbios_int_10h_f2h(); break;
		case 0xf3: pcbios_int_10h_f3h(); break;
		case 0xf4: pcbios_int_10h_f4h(); break;
		case 0xf5: pcbios_int_10h_f5h(); break;
		case 0xfa: pcbios_int_10h_fah(); break;
		case 0xfe: pcbios_int_10h_feh(); break;
		case 0xff: pcbios_int_10h_ffh(); break;
		default:
			unimplemented_10h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x11:
		// PC BIOS - Get Equipment List
		CPU_AX = msdos_get_equipment();
		break;
	case 0x12:
		// PC BIOS - Get Memory Size
		CPU_AX = *(UINT16 *)(mem + 0x413);
		break;
	case 0x13:
		// PC BIOS - Disk I/O
		{
			static UINT8 last = 0x00;
			CPU_SET_C_FLAG(0);
			switch(CPU_AH) {
			case 0x00: pcbios_int_13h_00h(); break;
			case 0x01: // get last status
				CPU_AH = last;
				break;
			case 0x02: pcbios_int_13h_02h(); break;
			case 0x03: pcbios_int_13h_03h(); break;
			case 0x04: pcbios_int_13h_04h(); break;
			case 0x08: pcbios_int_13h_08h(); break;
			case 0x0a: pcbios_int_13h_02h(); break;
			case 0x0b: pcbios_int_13h_03h(); break;
			case 0x0d: pcbios_int_13h_00h(); break;
			case 0x10: pcbios_int_13h_10h(); break;
			case 0x15: pcbios_int_13h_15h(); break;
			case 0x41: pcbios_int_13h_41h(); break;
			case 0x05: // format
			case 0x06:
			case 0x07:
				CPU_AH = 0x0c; // unsupported track or invalid media
				CPU_SET_C_FLAG(1);
				break;
			case 0x09:
			case 0x0c: // seek
			case 0x11: // recalib
			case 0x14:
			case 0x17:
				CPU_AH = 0x00; // successful completion
				break;
			case 0x21: // QUICKCACHE II v4.20 - Flush Cache
			case 0xa1: // Super PC-Kwik v3.20+ - Flush Cache
				CPU_AH = 0x01; // invalid function
				CPU_SET_C_FLAG(1);
				break;
			default:
				unimplemented_13h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
				CPU_AH = 0x01; // invalid function
				CPU_SET_C_FLAG(1);
				break;
			}
			last = CPU_AH;
		}
		break;
	case 0x14:
		// PC BIOS - Serial I/O
		switch(CPU_AH) {
		case 0x00: pcbios_int_14h_00h(); break;
		case 0x01: pcbios_int_14h_01h(); break;
		case 0x02: pcbios_int_14h_02h(); break;
		case 0x03: pcbios_int_14h_03h(); break;
		case 0x04: pcbios_int_14h_04h(); break;
		case 0x05: pcbios_int_14h_05h(); break;
#ifdef SUPPORT_FOSSIL
		case 0x06: pcbios_int_14h_06h(); break;
		case 0x07: pcbios_int_14h_07h(); break;
		case 0x08: pcbios_int_14h_08h(); break;
		case 0x09: pcbios_int_14h_09h(); break;
		case 0x0a: pcbios_int_14h_0ah(); break;
		case 0x0b: pcbios_int_14h_0bh(); break;
		case 0x0c: pcbios_int_14h_0ch(); break;
		case 0x0d: pcbios_int_14h_0dh(); break;
		case 0x0e: pcbios_int_14h_0eh(); break;
		case 0x0f: pcbios_int_14h_0fh(); break;
		case 0x10: pcbios_int_14h_10h(); break;
		case 0x11: pcbios_int_14h_11h(); break;
		case 0x12: pcbios_int_14h_12h(); break;
		case 0x13: pcbios_int_14h_13h(); break;
		case 0x14: pcbios_int_14h_14h(); break;
		case 0x15: pcbios_int_14h_15h(); break;
		case 0x16: pcbios_int_14h_16h(); break;
		case 0x17: pcbios_int_14h_17h(); break;
		case 0x18: pcbios_int_14h_18h(); break;
		case 0x19: pcbios_int_14h_19h(); break;
		case 0x1a: pcbios_int_14h_1ah(); break;
		case 0x1b: pcbios_int_14h_1bh(); break;
		case 0x7e: pcbios_int_14h_7eh(); break;
		case 0x7f: pcbios_int_14h_7fh(); break;
#endif
		default:
			unimplemented_14h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			break;
		}
		break;
	case 0x15:
		// PC BIOS
		CPU_SET_C_FLAG(0);
		switch(CPU_AH) {
		case 0x23: pcbios_int_15h_23h(); break;
		case 0x24: pcbios_int_15h_24h(); break;
		case 0x41: break;
		case 0x49: pcbios_int_15h_49h(); break;
		case 0x4f: CPU_SET_C_FLAG(1); break; // from DOSBox
		case 0x50: pcbios_int_15h_50h(); break;
		case 0x53: pcbios_int_15h_53h(); break;
		case 0x84: pcbios_int_15h_84h(); break;
		case 0x86: pcbios_int_15h_86h(); break;
		case 0x87: pcbios_int_15h_87h(); break;
		case 0x88: pcbios_int_15h_88h(); break;
		case 0x89: pcbios_int_15h_89h(); break;
		case 0x8a: pcbios_int_15h_8ah(); break;
		case 0x90: CPU_AH = 0x00; break; // from DOSBox
		case 0x91: CPU_AH = 0x00; break; // from DOSBox
		case 0xc0: pcbios_int_15h_c0h(); break;
#ifndef EXT_BIOS_TOP
		case 0xc1:
#endif
		case 0xc3: // PS50+ ???
		case 0xc4:
			CPU_AH = 0x86;
			CPU_SET_C_FLAG(1);
			break;
#ifdef EXT_BIOS_TOP
		case 0xc1: pcbios_int_15h_c1h(); break;
#endif
		case 0xc2: pcbios_int_15h_c2h(); break;
		case 0xc9: pcbios_int_15h_c9h(); break;
		case 0xca: pcbios_int_15h_cah(); break;
		case 0xe8: pcbios_int_15h_e8h(); break;
		default:
			unimplemented_15h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AH = 0x86;
			CPU_SET_C_FLAG(1);
			break;
		}
		break;
	case 0x16:
		// PC BIOS - Keyboard
		CPU_SET_C_FLAG(0);
		key_buffer_head = *(UINT16 *)(mem + 0x41a);
		switch(CPU_AH) {
		case 0x00: pcbios_int_16h_00h(); break;
		case 0x01: pcbios_int_16h_01h(); break;
		case 0x02: pcbios_int_16h_02h(); break;
		case 0x03: pcbios_int_16h_03h(); break;
		case 0x05: pcbios_int_16h_05h(); break;
		case 0x09: pcbios_int_16h_09h(); break;
		case 0x0a: pcbios_int_16h_0ah(); break;
		case 0x10: pcbios_int_16h_00h(); break;
		case 0x11: pcbios_int_16h_01h(); break;
		case 0x12: pcbios_int_16h_12h(); break;
		case 0x13: pcbios_int_16h_13h(); break;
		case 0x14: pcbios_int_16h_14h(); break;
		case 0x50: pcbios_int_16h_50h(); break;
		case 0x51: pcbios_int_16h_51h(); break;
		case 0x55: pcbios_int_16h_55h(); break;
		case 0x6f: pcbios_int_16h_6fh(); break;
		case 0xda: break; // unknown
		case 0xdb: break; // unknown
		case 0xf0: pcbios_int_16h_f0h(); break;
		case 0xf1: pcbios_int_16h_f1h(); break;
		case 0xf5: pcbios_int_16h_f5h(); break;
		case 0xf6: pcbios_int_16h_f6h(); break;
		case 0xff: break; // unknown
		default:
			unimplemented_16h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			break;
		}
		// if key buffer is read and becomes empty, and keyboard controller buffer has data,
		// raise IRQ 1 just now to update key buffer
		enter_key_buf_lock();
		if(!(kbd_status & 1) && (kbc_buffer != NULL) && !kbc_buffer->empty() && !pcbios_is_key_buffer_full()) {
			if(key_port_read) { // XYWrite handles 0xe0 without calling bios int 9 so make sure it's purged
				kbc_buffer->read();
			}
			if(!kbc_buffer->empty()) {
				int key_data = kbc_buffer->read_not_remove(0);
				kbd_data = (UINT8)((key_data >> 16) & 0xff);
				key_port_has_key = true;
				key_port_read = false;
				kbd_status |= 1;
				pic_req(0, 1, 1);
			}
		}
		leave_key_buf_lock();
		break;
	case 0x17:
		// PC BIOS - Printer
		CPU_SET_C_FLAG(0);
		switch(CPU_AH) {
		case 0x00: pcbios_int_17h_00h(); break;
		case 0x01: pcbios_int_17h_01h(); break;
		case 0x02: pcbios_int_17h_02h(); break;
		case 0x03: pcbios_int_17h_03h(); break;
		case 0x50: pcbios_int_17h_50h(); break;
		case 0x51: pcbios_int_17h_51h(); break;
		case 0x52: pcbios_int_17h_52h(); break;
		case 0x84: pcbios_int_17h_84h(); break;
		case 0x85: pcbios_int_17h_85h(); break;
		default:
			unimplemented_17h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			break;
		}
		break;
	case 0x1a:
		// PC BIOS - Timer
		CPU_SET_C_FLAG(0);
		switch(CPU_AH) {
		case 0x00: pcbios_int_1ah_00h(); break;
		case 0x01: break;
		case 0x02: pcbios_int_1ah_02h(); break;
		case 0x03: pcbios_int_1ah_03h(); break;
		case 0x04: pcbios_int_1ah_04h(); break;
		case 0x05: pcbios_int_1ah_05h(); break;
		case 0x0a: pcbios_int_1ah_0ah(); break;
		case 0x0b: break;
		case 0x35: break; // Word Perfect Third Party Interface?
		case 0x36: break; // Word Perfect Third Party Interface
		case 0x70: break; // SNAP? (Simple Network Application Protocol)
		case 0xb0: break; // Microsoft Real-Time Compression Interface (MRCI)
		case 0xb1: break; // PCI BIOS v2.0c+
		case 0xb4: break; // Intel Plug-and-Play Auto-Configuration
		default:
			unimplemented_1ah("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			break;
		}
		break;
	case 0x1b:
		mem[0x471] = 0x00;
		break;
/*
	case 0x1c:
		// user timer service
		break;
*/
	case 0x20:
		try {
			msdos_process_terminate(CPU_CS, retval, 1);
		} catch(...) {
			fatalerror("failed to terminate the process (PSP=%04X) by int 20h\n", CPU_CS);
		}
		break;
	case 0x30:
		// dummy interrupt for call 5
//		if(!(CPU_CL >= 0x00 && CPU_CL <= 0x24)) {
//			CPU_AL = 0x00;
//			break;
//		}
	case 0x21:
		if(num == 0x21 && CPU_AH != 0x50 && CPU_AH != 0x51 && CPU_AH != 0x62 && CPU_AH != 0x64 && CPU_AH < 0x6c) {
			// from DOSBox commit r4481 (Push registers for most DOS function calls)
			// This pretends INT 21h service pushes function entry registers onto the stack
			// and will fix crashes in specific utilities like UNLZEX
			
			// NOTE: IRET is already executed to leave INT 21h handler when we reach here
			// so IP, CS, and EFlags are at the top of dead stack
//			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP -  2) = CPU_EIP;
//			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP -  4) = CPU_CS;
//			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP -  6) = CPU_EFLAG;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP -  8) = CPU_ES;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 10) = CPU_DS;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 12) = CPU_BP;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 14) = CPU_DI;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 16) = CPU_SI;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 18) = CPU_DX;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 20) = CPU_CX;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 22) = CPU_BX;
			*(UINT16 *)(mem + CPU_SS_BASE + CPU_SP - 24) = CPU_AX;
		}
		dos_caller_regs.w.h = CPU_SS;
		dos_caller_regs.w.l = CPU_SP - 24;
		reg_ah = (num == 0x21) ? CPU_AH : CPU_CL;
		reg_al = CPU_AL;
		// MS-DOS System Call
		msdos_inc_indos();
		CPU_SET_C_FLAG(0);
		try {
			switch(reg_ah) {
			case 0x00: msdos_int_21h_00h(); break;
			case 0x01: msdos_int_21h_01h(); break;
			case 0x02: msdos_int_21h_02h(); break;
			case 0x03: msdos_int_21h_03h(); break;
			case 0x04: msdos_int_21h_04h(); break;
			case 0x05: msdos_int_21h_05h(); break;
			case 0x06: msdos_int_21h_06h(); break;
			case 0x07: msdos_int_21h_07h(); break;
			case 0x08: msdos_int_21h_08h(); break;
			case 0x09: msdos_int_21h_09h(); break;
			case 0x0a: msdos_int_21h_0ah(); break;
			case 0x0b: msdos_int_21h_0bh(); break;
			case 0x0c: msdos_int_21h_0ch(); break;
			case 0x0d: msdos_int_21h_0dh(); break;
			case 0x0e: msdos_int_21h_0eh(); break;
			case 0x0f: msdos_int_21h_0fh(); break;
			case 0x10: msdos_int_21h_10h(); break;
			case 0x11: msdos_int_21h_11h(); break;
			case 0x12: msdos_int_21h_12h(); break;
			case 0x13: msdos_int_21h_13h(); break;
			case 0x14: msdos_int_21h_14h(); break;
			case 0x15: msdos_int_21h_15h(); break;
			case 0x16: msdos_int_21h_16h(); break;
			case 0x17: msdos_int_21h_17h(); break;
			case 0x18: msdos_int_21h_18h(); break;
			case 0x19: msdos_int_21h_19h(); break;
			case 0x1a: msdos_int_21h_1ah(); break;
			case 0x1b: msdos_int_21h_1bh(); break;
			case 0x1c: msdos_int_21h_1ch(); break;
			case 0x1d: msdos_int_21h_1dh(); break;
			case 0x1e: msdos_int_21h_1eh(); break;
			case 0x1f: msdos_int_21h_1fh(); break;
			case 0x20: msdos_int_21h_20h(); break;
			case 0x21: msdos_int_21h_21h(); break;
			case 0x22: msdos_int_21h_22h(); break;
			case 0x23: msdos_int_21h_23h(); break;
			case 0x24: msdos_int_21h_24h(); break;
			case 0x25: msdos_int_21h_25h(); break;
			case 0x26: msdos_int_21h_26h(); break;
			case 0x27: msdos_int_21h_27h(); break;
			case 0x28: msdos_int_21h_28h(); break;
			case 0x29: msdos_int_21h_29h(); break;
			case 0x2a: msdos_int_21h_2ah(); break;
			case 0x2b: msdos_int_21h_2bh(); break;
			case 0x2c: msdos_int_21h_2ch(); break;
			case 0x2d: msdos_int_21h_2dh(); break;
			case 0x2e: msdos_int_21h_2eh(); break;
			case 0x2f: msdos_int_21h_2fh(); break;
			case 0x30: msdos_int_21h_30h(); break;
			case 0x31: msdos_int_21h_31h(); break;
			case 0x32: msdos_int_21h_32h(); break;
			case 0x33: msdos_int_21h_33h(); break;
			case 0x34: msdos_int_21h_34h(); break;
			case 0x35: msdos_int_21h_35h(); break;
			case 0x36: msdos_int_21h_36h(); break;
			case 0x37: msdos_int_21h_37h(); break;
			case 0x38: msdos_int_21h_38h(); break;
			case 0x39: msdos_int_21h_39h(0); break;
			case 0x3a: msdos_int_21h_3ah(0); break;
			case 0x3b: msdos_int_21h_3bh(0); break;
			case 0x3c: msdos_int_21h_3ch(); break;
			case 0x3d: msdos_int_21h_3dh(); break;
			case 0x3e: msdos_int_21h_3eh(); break;
			case 0x3f: msdos_int_21h_3fh(); break;
			case 0x40: msdos_int_21h_40h(); break;
			case 0x41: msdos_int_21h_41h(0); break;
			case 0x42: msdos_int_21h_42h(); break;
			case 0x43: msdos_int_21h_43h(0); break;
			case 0x44: msdos_int_21h_44h(); break;
			case 0x45: msdos_int_21h_45h(); break;
			case 0x46: msdos_int_21h_46h(); break;
			case 0x47: msdos_int_21h_47h(0); break;
			case 0x48: msdos_int_21h_48h(); break;
			case 0x49: msdos_int_21h_49h(); break;
			case 0x4a: msdos_int_21h_4ah(); break;
			case 0x4b: msdos_int_21h_4bh(); break;
			case 0x4c: msdos_int_21h_4ch(); break;
			case 0x4d: msdos_int_21h_4dh(); break;
			case 0x4e: msdos_int_21h_4eh(); break;
			case 0x4f: msdos_int_21h_4fh(); break;
			case 0x50: msdos_int_21h_50h(); break;
			case 0x51: msdos_int_21h_51h(); break;
			case 0x52: msdos_int_21h_52h(); break;
			case 0x53: msdos_int_21h_53h(); break;
			case 0x54: msdos_int_21h_54h(); break;
			case 0x55: msdos_int_21h_55h(); break;
			case 0x56: msdos_int_21h_56h(0); break;
			case 0x57: msdos_int_21h_57h(); break;
			case 0x58: msdos_int_21h_58h(); break;
			case 0x59: msdos_int_21h_59h(); break;
			case 0x5a: msdos_int_21h_5ah(); break;
			case 0x5b: msdos_int_21h_5bh(); break;
			case 0x5c: msdos_int_21h_5ch(); break;
			case 0x5d: msdos_int_21h_5dh(); break;
			case 0x5e: msdos_int_21h_5eh(); break;
			case 0x5f: msdos_int_21h_5fh(); break;
			case 0x60: msdos_int_21h_60h(0); break;
			case 0x61: msdos_int_21h_61h(); break;
			case 0x62: msdos_int_21h_62h(); break;
			case 0x63: msdos_int_21h_63h(); break;
			// 0x64: Set Device Driver Lockahead Flag
			case 0x65: msdos_int_21h_65h(); break;
			case 0x66: msdos_int_21h_66h(); break;
			case 0x67: msdos_int_21h_67h(); break;
			case 0x68: msdos_int_21h_68h(); break;
			case 0x69: msdos_int_21h_69h(); break;
			case 0x6a: msdos_int_21h_6ah(); break;
			case 0x6b: msdos_int_21h_6bh(); break;
			case 0x6c: msdos_int_21h_6ch(0); break;
			case 0x6d: // Find First ROM Program
			case 0x6e: // Find Next ROM Program
			case 0x6f: // Get/Set ROM Scan Start Address
				CPU_AL = 0x00; // if not supported (DOS <5, MS-DOS 5+ non-ROM versions)
				break;
			case 0x70: msdos_int_21h_70h(); break;
			case 0x71: // Windows95 - Long Filename Functions
				switch(CPU_AL) {
				case 0x0d: msdos_int_21h_710dh(); break;
				case 0x39: msdos_int_21h_39h(1); break;
				case 0x3a: msdos_int_21h_3ah(1); break;
				case 0x3b: msdos_int_21h_3bh(1); break;
				case 0x41: msdos_int_21h_7141h(); break;
				case 0x43: msdos_int_21h_43h(1); break;
				case 0x47: msdos_int_21h_47h(1); break;
				case 0x4e: msdos_int_21h_714eh(); break;
				case 0x4f: msdos_int_21h_714fh(); break;
				case 0x56: msdos_int_21h_56h(1); break;
				case 0x60: msdos_int_21h_60h(1); break;
				case 0x6c: msdos_int_21h_6ch(1); break;
				case 0xa0: msdos_int_21h_71a0h(); break;
				case 0xa1: msdos_int_21h_71a1h(); break;
				case 0xa6: msdos_int_21h_71a6h(); break;
				case 0xa7: msdos_int_21h_71a7h(); break;
				case 0xa8: msdos_int_21h_71a8h(); break;
				case 0xa9: msdos_int_21h_6ch(1); break;
				case 0xaa: msdos_int_21h_71aah(); break;
				default:
					unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
					CPU_AX = 0x7100;
					CPU_SET_C_FLAG(1);
					break;
				}
				break;
			case 0x72: // Windows95 beta - LFN FindClose
//				unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x21, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
				CPU_AX = 0x7200;
				CPU_SET_C_FLAG(1);
				break;
			case 0x73: // Windows95 - FAT32 Functions
				switch(CPU_AL) {
				case 0x00: msdos_int_21h_7300h(); break;
				// 0x01: Set Drive Locking ???
				case 0x02: msdos_int_21h_7302h(); break;
				case 0x03: msdos_int_21h_7303h(); break;
				// 0x04: Set DPB to Use for Formatting
				// 0x05: Extended Absolute Disk Read/Write
				default:
					unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
					CPU_AX = 0x7300;
					CPU_SET_C_FLAG(1);
					break;
				}
				break;
			case 0xc8: // Windows XP COMMAND.COM calls this
				CPU_AX = 0x01;
				CPU_SET_C_FLAG(1);
				break;
			case 0xdb: msdos_int_21h_dbh(); break;
			case 0xdc: msdos_int_21h_dch(); break;
			default:
				unimplemented_21h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
				CPU_AX = 0x01;
				CPU_SET_C_FLAG(1);
				break;
			}
		} catch(int error) {
			CPU_AX = error;
			CPU_SET_C_FLAG(1);
		} catch(...) {
			CPU_AX = 0x1f; // general failure
			CPU_SET_C_FLAG(1);
		}
		if(CPU_C_FLAG) {
			sda_t *sda = (sda_t *)(mem + SDA_TOP);
			sda->int21h_5d0ah_called = 0;
			sda->extended_error_code = CPU_AX;
			sda->error_class = msdos_error_class(sda->extended_error_code);
			sda->suggested_action = 1; // retry
			sda->locus_of_last_error = 1; // unknown
		}
		if(reg_ah != 0x06 && reg_ah != 0x07 && !(reg_ah == 0x0c && (reg_al == 0x06 ||reg_al == 0x07))) {
			if(ctrl_break_checking ? msdos_check_ctrl_break() : (ctrl_break_detected || ctrl_c_detected)) {
				// raise int 23h
				if(*(UINT16 *)(mem + 4 * 0x23 + 0) == (IRET_SIZE + 5 * 0x23) &&
				   *(UINT16 *)(mem + 4 * 0x23 + 2) == (IRET_TOP >> 4)) {
					// int 23h handler is not hooked, so terminate current process without raising int 23h
					try {
						if(pipe_in_file[0] != '\0' || pipe_out_file[0] != '\0' || pipe_remain[0] != '\0') {
							pipe_aborted = true;
						}
						msdos_process_terminate(current_psp, (retval & 0xff) | 0x100, 1);
					} catch(...) {
						fatalerror("failed to terminate the current process by int 23h\n");
					}
				} else {
					// call int 23h routine is at DUMMY_TOP + DUMMY_INT_23H
					CPU_CALL_FAR(DUMMY_TOP >> 4, DUMMY_INT_23H);
				}
				ctrl_break_detected = ctrl_break_pressed = ctrl_c_detected = ctrl_c_pressed = false;
			}
		}
		msdos_dec_indos();
		break;
	case 0x22:
		fatalerror("int 22h (terminate address)\n");
	case 0x23:
/*
		try {
			if(pipe_in_file[0] != '\0' || pipe_out_file[0] != '\0' || pipe_remain[0] != '\0') {
				pipe_aborted = true;
			}
			msdos_process_terminate(current_psp, (retval & 0xff) | 0x100, 1);
		} catch(...) {
			fatalerror("failed to terminate the current process by int 23h\n");
		}
*/
		break;
	case 0x24:
/*
		try {
			if(pipe_in_file[0] != '\0' || pipe_out_file[0] != '\0' || pipe_remain[0] != '\0') {
				pipe_aborted = true;
			}
			msdos_process_terminate(current_psp, (retval & 0xff) | 0x200, 1);
		} catch(...) {
			fatalerror("failed to terminate the current process by int 24h\n");
		}
*/
		msdos_int_24h();
		break;
	case 0x25:
		msdos_inc_indos();
		msdos_int_25h();
		msdos_dec_indos();
		break;
	case 0x26:
		msdos_inc_indos();
		msdos_int_26h();
		msdos_dec_indos();
		break;
	case 0x27:
		try {
			msdos_int_27h();
		} catch(...) {
			fatalerror("failed to terminate the process (PSP=%04X) by int 27h\n", CPU_CS);
		}
		break;
	case 0x28:
		InputSleep(10);
		break;
	case 0x29:
		msdos_int_29h();
		break;
	case 0x2e:
		msdos_int_2eh();
		break;
	case 0x2f:
		// multiplex interrupt
		switch(CPU_AH) {
		case 0x05: msdos_int_2fh_05h(); break;
		case 0x06: msdos_int_2fh_06h(); break;
		case 0x10: msdos_int_2fh_10h(); break;
#ifdef SUPPORT_MSCDEX
		case 0x11: msdos_int_2fh_11h(); break;
#endif
		case 0x12: msdos_int_2fh_12h(); break;
		case 0x13: msdos_int_2fh_13h(); break;
		case 0x14: msdos_int_2fh_14h(); break;
		case 0x15: msdos_int_2fh_15h(); break;
		case 0x16: msdos_int_2fh_16h(); break;
		case 0x17: msdos_int_2fh_17h(); break;
//		case 0x19: msdos_int_2fh_19h(); break; // SHELLB.COM is not installed
		case 0x1a: msdos_int_2fh_1ah(); break;
		case 0x40: msdos_int_2fh_40h(); break;
		case 0x43: msdos_int_2fh_43h(); break;
//		case 0x46: msdos_int_2fh_46h(); break; // Windows v3.0 is not installed
//		case 0x48: msdos_int_2fh_48h(); break; // DOSKEY is not installed
		case 0x4a: msdos_int_2fh_4ah(); break;
		case 0x4b: msdos_int_2fh_4bh(); break;
//		case 0x4d: msdos_int_2fh_4dh(); break; // KKCFUNC is not installed
		case 0x4f: msdos_int_2fh_4fh(); break;
		case 0x55: msdos_int_2fh_55h(); break;
//		case 0x56: msdos_int_2fh_56h(); break; // INTERLNK is not installed
		case 0x74: msdos_int_2fh_74h(); break;
		case 0xad: msdos_int_2fh_adh(); break;
		case 0xae: msdos_int_2fh_aeh(); break;
		case 0xb7: msdos_int_2fh_b7h(); break;
		case 0xb8: msdos_int_2fh_b8h(); break;
		default:
			unimplemented_2fh("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x2f, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			break;
		}
		break;
/*
	case 0x30:
		// dummy interrupt for call 5
		break;
*/
	case 0x33:
		switch(CPU_AH) {
		case 0x00:
			// Mouse
			switch(CPU_AX) {
			case 0x0000: msdos_int_33h_0000h(); break;
			case 0x0001: msdos_int_33h_0001h(); break;
			case 0x0002: msdos_int_33h_0002h(); break;
			case 0x0003: msdos_int_33h_0003h(); break;
			case 0x0004: msdos_int_33h_0004h(); break;
			case 0x0005: msdos_int_33h_0005h(); break;
			case 0x0006: msdos_int_33h_0006h(); break;
			case 0x0007: msdos_int_33h_0007h(); break;
			case 0x0008: msdos_int_33h_0008h(); break;
			case 0x0009: msdos_int_33h_0009h(); break;
			case 0x000a: msdos_int_33h_000ah(); break;
			case 0x000b: msdos_int_33h_000bh(); break;
			case 0x000c: msdos_int_33h_000ch(); break;
			case 0x000d: break; // MS MOUSE v1.0+ - Light Pen Emulation On
			case 0x000e: break; // MS MOUSE v1.0+ - Light Pen Emulation Off
			case 0x000f: msdos_int_33h_000fh(); break;
			case 0x0010: break; // MS MOUSE v1.0+ - Define Screen Region for Updating
			case 0x0011: msdos_int_33h_0011h(); break;
			case 0x0012: CPU_AX = 0xffff; break; // MS MOUSE - Set Large Graphics Cursor Block
			case 0x0013: break; // MS MOUSE v5.0+ - Define Double-Speed Threshold
			case 0x0014: msdos_int_33h_0014h(); break;
			case 0x0015: msdos_int_33h_0015h(); break;
			case 0x0016: msdos_int_33h_0016h(); break;
			case 0x0017: msdos_int_33h_0017h(); break;
			case 0x0018: msdos_int_33h_0018h(); break;
			case 0x0019: msdos_int_33h_0019h(); break;
			case 0x001a: msdos_int_33h_001ah(); break;
			case 0x001b: msdos_int_33h_001bh(); break;
			case 0x001c: break; // MS MOUSE v6.0+ - Set Interrupt Rate
			case 0x001d: msdos_int_33h_001dh(); break;
			case 0x001e: msdos_int_33h_001eh(); break;
			case 0x001f: msdos_int_33h_001fh(); break;
			case 0x0020: msdos_int_33h_0020h(); break;
			case 0x0021: msdos_int_33h_0021h(); break;
			case 0x0022: msdos_int_33h_0022h(); break;
			case 0x0023: msdos_int_33h_0023h(); break;
			case 0x0024: msdos_int_33h_0024h(); break;
			case 0x0025: msdos_int_33h_0025h(); break;
			case 0x0026: msdos_int_33h_0026h(); break;
			case 0x0027: msdos_int_33h_0027h(); break;
			case 0x0028: msdos_int_33h_0028h(); break;
			case 0x0029: msdos_int_33h_0029h(); break;
			case 0x002a: msdos_int_33h_002ah(); break;
			// 0x002b: MS MOUSE v7.0+ - Load Acceleration Profiles
			// 0x002c: MS MOUSE v7.0+ - Get Acceleration Profiles
			// 0x002d: MS MOUSE v7.0+ - Select Acceleration Profile
			// 0x002e: MS MOUSE v8.10+ - Set Acceleration Profile Names
			case 0x002f: break; // Mouse Hardware Reset
			// 0x0030: MS MOUSE v7.04+ - Get/Set BallPoint Information
			case 0x0031: msdos_int_33h_0031h(); break;
			case 0x0032: msdos_int_33h_0032h(); break;
			// 0x0033: MS MOUSE v7.05+ - Get Switch Settings And Acceleration Profile Data
			// 0x0034: MS MOUSE v8.0+ - Get Initialization File
			// 0x0035: MS MOUSE v8.10+ - LCD Screen Large Pointer Support
			case 0x004d: msdos_int_33h_004dh(); break;
			case 0x006d: msdos_int_33h_006dh(); break;
			default:
				unimplemented_33h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
				break;
			}
			break;
		default:
			unimplemented_33h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			break;
		}
		break;
	case 0x40:
		// dummy interrupt for several services
		{
			UINT32 ret_pc = CPU_TRANS_CODE_ADDR(CPU_CS, CPU_EIP);
			
			if(ret_pc == DUMMY_TOP + DUMMY_CASE_MAP + 2) {
				// case map routine (pointed in the country info)
				if(CPU_AL >= 0x80) {
					char tmp[2] = {0};
					tmp[0] = CPU_AL;
					msdos_strupr(tmp);
					CPU_AL = tmp[0];
				}
			} else if(ret_pc == DUMMY_TOP + DUMMY_READ_FONT_IMG + 2) {
				// font read routine (pointed by int 15h, ax=5000h)
				CPU_AL = 0x86; // not supported
				CPU_SET_C_FLAG(1);
			} else if(ret_pc == DUMMY_TOP + DUMMY_READ_ERR_MSG + 2) {
				// parameter error message read routine (pointed by int 2fh, ax=122eh, dl=08h)
				USHORT lang = get_message_lang();
				UINT16 code = CPU_AX;
				if(code & 0xf0) {
					code = (code & 7) | ((code & 0x10) >> 1);
				}
				const char *message = msdos_param_error_message(code);
				*(UINT8 *)(mem + WORK_TOP) = (UINT8)strlen(message);
				strcpy((char *)(mem + WORK_TOP + 1), message);
				CPU_LOAD_SREG(CPU_ES_INDEX, WORK_TOP >> 4);
				CPU_DI = 0x0000;
			} else if(ret_pc == DUMMY_TOP + DUMMY_ALT_PAGE_MAP + 7) {
				// end of alter page map and call (pointed by int 67h, ax=5600h/5601h
				UINT16 handles[4], pages[4];
				
				// pop old mapping data in new mapping
				for(int i = 0; i < 4; i++) {
					pages  [3 - i] = CPU_POP();
					handles[3 - i] = CPU_POP();
				}
				// restore old mapping
				for(int i = 0; i < 4; i++) {
					UINT16 handle = handles[i];
					UINT16 page   = pages  [i];
					
					if(handle >= 1 && handle <= MAX_EMS_HANDLES && ems_handles[handle].allocated && page < ems_handles[handle].pages) {
						ems_map_page(i, handle, page);
					} else {
						ems_unmap_page(i);
					}
				}
				// do ret_far (pop cs/ip) in old mapping
			} else if(ret_pc == DUMMY_TOP + DUMMY_VXD_VTD + 2) {
				// VxD V86 API: Virtual Timer Device (pointed by int 2fh, ax=1684h, bx=0005h)
				CPU_SET_C_FLAG(0);
				msdos_vxd_vtd();
			} else if(ret_pc == DUMMY_TOP + DUMMY_VXD_SHELL + 2) {
				// VxD V86 API: Windows Shell VxD (pointed by int 2fh, ax=1684h, bx=0017h)
				CPU_SET_C_FLAG(0);
				msdos_vxd_shell();
			} else if(ret_pc == DUMMY_TOP + DUMMY_INT_23H + 2) {
				// before raising int 23h
				((sda_t *)(mem + SDA_TOP))->sp_int_23h = CPU_SP;
			} else if(ret_pc == DUMMY_TOP + DUMMY_INT_23H + 6) {
				// returned from int 23h handler
				// if int 23h handler terminates his process, we don't reach here
				if(((sda_t *)(mem + SDA_TOP))->sp_int_23h != CPU_SP) {
					// int 23h handler seems to have been exited by retf, not iret
					// so flags at top of stack should be removed
					CPU_POP();
					// terminate current process if carry is set by int 23h handler
					if(CPU_C_FLAG) {
						try {
							if(pipe_in_file[0] != '\0' || pipe_out_file[0] != '\0' || pipe_remain[0] != '\0') {
								pipe_aborted = true;
							}
							msdos_process_terminate(current_psp, (retval & 0xff) | 0x100, 1);
						} catch(...) {
							fatalerror("failed to terminate the current process by int 23h\n");
						}
					}
				}
			}
		}
		break;
/*
	case 0x41:
		// int 41h is used for Windows debugging kernel
		break;
*/
	case 0x42:
		// dummy interrupt for EMS (int 67h)
		switch(CPU_AH) {
		case 0x40: msdos_int_67h_40h(); break;
		case 0x41: msdos_int_67h_41h(); break;
		case 0x42: msdos_int_67h_42h(); break;
		case 0x43: msdos_int_67h_43h(); break;
		case 0x44: msdos_int_67h_44h(); break;
		case 0x45: msdos_int_67h_45h(); break;
		case 0x46: msdos_int_67h_46h(); break;
		case 0x47: msdos_int_67h_47h(); break;
		case 0x48: msdos_int_67h_48h(); break;
		// 0x49: LIM EMS - Reserved - Get I/O Port Address (Undocumented in EMS 3.2)
		// 0x4a: LIM EMS - Reserved - Get Translation Array (Undocumented in EMS 3.2)
		case 0x4b: msdos_int_67h_4bh(); break;
		case 0x4c: msdos_int_67h_4ch(); break;
		case 0x4d: msdos_int_67h_4dh(); break;
		case 0x4e: msdos_int_67h_4eh(); break;
		case 0x4f: msdos_int_67h_4fh(); break;
		case 0x50: msdos_int_67h_50h(); break;
		case 0x51: msdos_int_67h_51h(); break;
		case 0x52: msdos_int_67h_52h(); break;
		case 0x53: msdos_int_67h_53h(); break;
		case 0x54: msdos_int_67h_54h(); break;
		case 0x55: msdos_int_67h_55h(); break;
		case 0x56: msdos_int_67h_56h(); break;
		case 0x57: msdos_int_67h_57h(); break;
		case 0x58: msdos_int_67h_58h(); break;
		case 0x59: msdos_int_67h_59h(); break;
		case 0x5a: msdos_int_67h_5ah(); break;
		case 0x5b: msdos_int_67h_5bh(); break;
		// 0x5c: LIM EMS 4.0 - Prepare Expanded Memory Hardware For Warm Boot
		case 0x5d: msdos_int_67h_5dh(); break;
		case 0x70: msdos_int_67h_70h(); break;
		// 0xde: VCPI
		case 0xde: msdos_int_67h_deh(); break;
		default:
			unimplemented_67h("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", 0x67, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_AH = 0x84;
			break;
		}
		break;
#ifdef SUPPORT_XMS
	case 0x43:
		// dummy interrupt for XMS (call far)
		try {
			switch(CPU_AH) {
			case 0x00: msdos_call_xms_00h(); break;
			case 0x01: msdos_call_xms_01h(); break;
			case 0x02: msdos_call_xms_02h(); break;
			case 0x03: msdos_call_xms_03h(); break;
			case 0x04: msdos_call_xms_04h(); break;
			case 0x05: msdos_call_xms_05h(); break;
			case 0x06: msdos_call_xms_06h(); break;
			case 0x07: msdos_call_xms_07h(); break;
			case 0x08: msdos_call_xms_08h(); break;
			case 0x09: msdos_call_xms_09h(); break;
			case 0x0a: msdos_call_xms_0ah(); break;
			case 0x0b: msdos_call_xms_0bh(); break;
			case 0x0c: msdos_call_xms_0ch(); break;
			case 0x0d: msdos_call_xms_0dh(); break;
			case 0x0e: msdos_call_xms_0eh(); break;
			case 0x0f: msdos_call_xms_0fh(); break;
			case 0x10: msdos_call_xms_10h(); break;
			case 0x11: msdos_call_xms_11h(); break;
			case 0x12: msdos_call_xms_12h(); break;
#if defined(HAS_I386)
			case 0x88: msdos_call_xms_88h(); break;
			case 0x89: msdos_call_xms_89h(); break;
			case 0x8e: msdos_call_xms_8eh(); break;
			case 0x8f: msdos_call_xms_8fh(); break;
#endif
			default:
				unimplemented_xms("call XMS (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
				CPU_AX = 0x0000;
				CPU_BL = 0x80; // function not implemented
				break;
			}
		} catch(...) {
			CPU_AX = 0x0000;
			CPU_BL = 0x8f; // unrecoverable driver error
		}
		break;
#endif
	case 0x44:
		// IRQ 12 (mouse)
		mouse_push_ax = CPU_AX;
		mouse_push_bx = CPU_BX;
		mouse_push_cx = CPU_CX;
		mouse_push_dx = CPU_DX;
		mouse_push_si = CPU_SI;
		mouse_push_di = CPU_DI;
		mouse_push_ds = CPU_DS;
		mouse_push_es = CPU_ES;
		
		if(mouse.status_irq && mouse.call_addr.dw) {
			CPU_AX = mouse.status_irq;
			CPU_BX = mouse.get_buttons();
			CPU_CX = max(mouse.min_position.x & ~7, min(mouse.max_position.x & ~7, mouse.position.x));
			CPU_DX = max(mouse.min_position.y & ~7, min(mouse.max_position.y & ~7, mouse.position.y));
			CPU_SI = CPU_CX * mouse.mickey.x / 8;
			CPU_DI = CPU_DX * mouse.mickey.y / 8;
			
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 2] = 0x9a;	// call far
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 3] = mouse.call_addr.w.l & 0xff;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 4] = mouse.call_addr.w.l >> 8;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 5] = mouse.call_addr.w.h & 0xff;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 6] = mouse.call_addr.w.h >> 8;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 7] = 0xcd;	// int 46h (dummy)
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 8] = 0x46;
			break;
		}
		for(int i = 0; i < 8; i++) {
			if((mouse.status_irq_alt & (1 << i)) && mouse.call_addr_alt[i].dw) {
				CPU_AX = mouse.status_irq_alt;
				CPU_BX = mouse.get_buttons();
				CPU_CX = max(mouse.min_position.x & ~7, min(mouse.max_position.x & ~7, mouse.position.x));
				CPU_DX = max(mouse.min_position.y & ~7, min(mouse.max_position.y & ~7, mouse.position.y));
				CPU_SI = CPU_CX * mouse.mickey.x / 8;
				CPU_DI = CPU_DX * mouse.mickey.y / 8;
				
				mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 2] = 0x9a;	// call far
				mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 3] = mouse.call_addr_alt[i].w.l & 0xff;
				mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 4] = mouse.call_addr_alt[i].w.l >> 8;
				mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 5] = mouse.call_addr_alt[i].w.h & 0xff;
				mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 6] = mouse.call_addr_alt[i].w.h >> 8;
				mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 7] = 0xcd;	// int 46h (dummy)
				mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 8] = 0x46;
				break;
			}
		}
		if(mouse.status_irq_ps2 && mouse.call_addr_ps2.dw && mouse.enabled_ps2) {
			UINT16 data_1st, data_2nd, data_3rd;
			pcbios_read_from_ps2_mouse(&data_1st, &data_2nd, &data_3rd);
			CPU_PUSH(data_1st);
			CPU_PUSH(data_2nd);
			CPU_PUSH(data_3rd);
			CPU_PUSH(0x0000);
			
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 2] = 0x9a;	// call far
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 3] = mouse.call_addr_ps2.w.l & 0xff;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 4] = mouse.call_addr_ps2.w.l >> 8;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 5] = mouse.call_addr_ps2.w.h & 0xff;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 6] = mouse.call_addr_ps2.w.h >> 8;
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 7] = 0xcd;	// int 45h (dummy)
			mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 8] = 0x45;
			break;
		}
		// invalid call addr :-(
		mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 2] = 0x90;	// nop
		mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 3] = 0x90;	// nop
		mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 4] = 0x90;	// nop
		mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 5] = 0x90;	// nop
		mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 6] = 0x90;	// nop
		mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 7] = 0xcd;	// int 46h (dummy)
		mem[DUMMY_TOP + DUMMY_IRQ_MOUSE + 8] = 0x46;
		break;
	case 0x45:
		// end of PS/2 mouse BIOS
		CPU_POP();
		CPU_POP();
		CPU_POP();
		CPU_POP();
	case 0x46:
		// end of IRQ 12 (mouse)
		CPU_AX = mouse_push_ax;
		CPU_BX = mouse_push_bx;
		CPU_CX = mouse_push_cx;
		CPU_DX = mouse_push_dx;
		CPU_SI = mouse_push_si;
		CPU_DI = mouse_push_di;
		CPU_LOAD_SREG(CPU_DS_INDEX, mouse_push_ds);
		CPU_LOAD_SREG(CPU_ES_INDEX, mouse_push_es);
		
		// EOI
		if((pic[1].isr &= ~(1 << 4)) == 0) {
			pic[0].isr &= ~(1 << 2); // master
		}
		pic_update();
		break;
/*
	case 0x4a:
		// int 4Ah is used for user alarm
		break;
	case 0x4b:
		// int 4Bh is used for IBM SCSI interface and the Virtual DMA
		break;
*/
	case 0x4c:
		// dummy interrupt for ATOK5 (int 6Fh)
		switch(CPU_AH) {
		case 0x01: atok_int_6fh_01h(); break;
		case 0x02: atok_int_6fh_02h(); break;
		case 0x03: atok_int_6fh_03h(); break;
		case 0x04: atok_int_6fh_04h(); break;
		case 0x05: atok_int_6fh_05h(); break;
		case 0x0b: atok_int_6fh_0bh(); break;
		case 0x0f: break;
		case 0x10: break;
		case 0x11: break;
		case 0x12: break;
		case 0x66: atok_int_6fh_66h(); break;
		}
		break;
/*
	case 0x5c:
		// int 5ch is used for NetBIOS
		break;
	case 0x67:
		// int 67h handler is in EMS device driver (EMMXXXX0) and it calls int 42h
		// NOTE: some softwares get address of int 67h handler and recognize the address is in EMS device driver
		break;
	case 0x6f:
		// int 6Fh handler is in ATOK5 device driver and it calls int 4Ch
		// NOTE: some softwares get address of int 6fh handler and recognize the address is in ATOK5 device driver
		break;
*/
	case 0x70:
	case 0x71:
	case 0x72:
	case 0x73:
	case 0x74:
	case 0x75:
	case 0x76:
	case 0x77:
		// EOI
		if((pic[1].isr &= ~(1 << (num - 0x70))) == 0) {
			pic[0].isr &= ~(1 << 2); // master
		}
		pic_update();
		break;
	default:
//		fatalerror("int %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		break;
	}
	
	// update cursor position
	if(cursor_moved) {
		pcbios_update_cursor_position();
		cursor_moved = false;
		cursor_moved_no_idle = true;
	}
#ifdef ENABLE_DEBUG_SYSCALL
	if(num != 0x08 && num != 0x1c && fp_debug_log != NULL) {
		fprintf(fp_debug_log, "out %02Xh (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X [%c%c])\n", num, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES, CPU_C_FLAG ? 'C' : '-', CPU_Z_FLAG ? 'Z' : '-');
	}
#endif
}

// init

#if defined(HAS_I286) || defined(HAS_I386)
void msdos_start_dpmi_host(const char *command, param_block_t *param)
{
	char host[MAX_PATH], tail[128];

	// keep the command and its param block (at WORK_TOP) until the host is resident
	my_strcpy_s(dpmi_command, sizeof(dpmi_command), command);
	memcpy(dpmi_command_param, mem + WORK_TOP, sizeof(dpmi_command_param));

	if(dpmi_host_path[0] != '\0') {
		my_strcpy_s(host, sizeof(host), dpmi_host_path);
	} else {
		// HDPMI32.EXE next to msdos.exe, else in the PATH
		char path[MAX_PATH], *slash;
		GetModuleFileNameA(NULL, path, MAX_PATH);
		if((slash = my_strrchr(path, '\\')) != NULL) {
			strcpy(slash + 1, "HDPMI32.EXE");
		}
		my_strcpy_s(host, sizeof(host), (slash != NULL && my_access(path, 0) == 0) ? path : "HDPMI32.EXE");
	}
	if(dpmi_host_opt[0] != '\0') {
		my_strcpy_s(tail, sizeof(tail), dpmi_host_opt);
	} else {
		// the switch that keeps the host resident after its first client
		const char *name = msdos_file_name(host);
		if(_strnicmp(name, "HDPMI", 5) == 0) {
			my_strcpy_s(tail, sizeof(tail), " -r");
		} else if(_strnicmp(name, "CWSDPMI", 7) == 0) {
			my_strcpy_s(tail, sizeof(tail), " -p");
		} else {
			tail[0] = '\0';
		}
	}
	cmd_line_t *cmd_line = (cmd_line_t *)(mem + WORK_TOP + 56);
	cmd_line->len = (UINT8)strlen(tail);
	memcpy(cmd_line->cmd, tail, cmd_line->len);
	cmd_line->cmd[cmd_line->len] = 0x0d;
	msdos_init_fcb_in_psp((fcb_t *)(mem + WORK_TOP + 24), NULL);
	msdos_init_fcb_in_psp((fcb_t *)(mem + WORK_TOP + 40), NULL);

	try {
		if(msdos_process_exec(host, param, 0, true)) {
			fatalerror("DPMI host '%s' not found\n", host);
		}
	} catch(...) {
		fatalerror("failed to start DPMI host '%s' because of unexpected exeption\n", host);
	}
	dpmi_host_psp = current_psp;
}

void msdos_start_dpmi_command(int ret)
{
	// the DPMI host has terminated: the command it was started for starts now
	dpmi_host_psp = 0;
	if((ret >> 8) != 3) {
		fprintf(stderr, "warning: the DPMI host did not stay resident (exit code %d)\n", ret & 0xff);
	}
	memcpy(mem + WORK_TOP, dpmi_command_param, sizeof(dpmi_command_param));
	param_block_t *param = (param_block_t *)(mem + WORK_TOP);
	if(msdos_process_exec(dpmi_command, param, 0, true)) {
		fatalerror("'%s' not found\n", dpmi_command);
	}
}
#endif

int msdos_init(int argc, char *argv[], char *envp[], int standard_env, int msdos_path_only)
{
	// NOTE: global variables will be automatically initialized to zero in usual C++
	// so I comment-out some memset(), but don't remove them to clarify the intention of initialization
	
	// init memory
	if(video_card_type != VIDEO_CARD_MDA) {
		#ifdef SUPPORT_GRAPHIC_SCREEN
			MEMORY_END = VGA_VRAM_TOP;
		#else
			MEMORY_END = TEXT_VRAM_TOP;
		#endif
	} else {
		MEMORY_END = MDA_VRAM_TOP;
	}
#if 0
	memset(mem, 0, sizeof(mem));
#endif
	// NLS stuff (this should be done first for msdos_strupr)
	msdos_nls_tables_init();
	
	// init file handler
#if 0
	memset(file_handler, 0, sizeof(file_handler));
#endif
	msdos_file_handler_open(0, "STDIN", _isatty(0), 0, 0x80d3, 0);
	msdos_file_handler_open(1, "STDOUT", _isatty(1), 1, 0x80d3, 0);
	msdos_file_handler_open(2, "STDERR", _isatty(2), 1, 0x80d3, 0);
#ifdef MAP_AUX_DEVICE_TO_FILE
	if(_open("stdaux.txt", _O_RDWR | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE) == 3) {
#else
	if(_open("NUL", _O_RDWR | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE) == 3) {
#endif
		msdos_file_handler_open(3, "STDAUX", 0, 2, 0x80c0, 0);
	}
	if(_open("NUL", _O_WRONLY | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE) == 4) {
//		msdos_file_handler_open(4, "STDPRN", 0, 1, 0xa8c0, 0, 0, 1); // LPT1
		msdos_file_handler_open(4, "STDPRN", 0, 1, 0x80a0, 0, 0, 1); // LPT1
	}
	int res;
	res = _dup2(0, DUP_STDIN);
	res = _dup2(1, DUP_STDOUT);
	res = _dup2(2, DUP_STDERR);
	res = _dup2(3, DUP_STDAUX);
	res = _dup2(4, DUP_STDPRN);
	
	// init mouse
#if 0
	memset(&mouse, 0, sizeof(mouse));
#endif
	mouse.enabled = true;	// from DOSBox
	mouse.hidden = 1;	// hidden in default ???
	mouse.old_hidden = 1;	// from DOSBox
	mouse.max_position.x = 8 * (scr_width  - 1);
	mouse.max_position.y = 8 * (scr_height - 1);
	mouse.mickey.x = 8;
	mouse.mickey.y = 16;
	
#ifdef SUPPORT_XMS
	// init XMS
	msdos_xms_init();
#endif
#ifdef SUPPORT_VDD
	vdd_init();
#endif
	
#if 0
	// init process
	memset(process, 0, sizeof(process));
#endif
	
	// init DTA info
	msdos_dta_info_init();
	
	// BIOS data area
	CONSOLE_SCREEN_BUFFER_INFO csbi;
	MyGetConsoleScreenBufferInfo(hConOut, &csbi);
//	CONSOLE_FONT_INFO cfi;
//	GetCurrentConsoleFont(hConOut, FALSE, &cfi);
	
	int regen = min(scr_width * scr_height * 2, 0x8000);
	if(video_card_type == VIDEO_CARD_MDA) {
		text_vram_top_address = MDA_VRAM_TOP;
	} else {
		text_vram_top_address = TEXT_VRAM_TOP;
	}
	text_vram_end_address = text_vram_top_address + regen;
	shadow_buffer_top_address = SHADOW_BUF_TOP;
	shadow_buffer_end_address = shadow_buffer_top_address + regen;
	cursor_position_address = 0x450 + mem[0x462] * 2;
	
	if(regen > 0x4000) {
		regen = 0x8000;
		vram_pages = 1;
	} else if(regen > 0x2000) {
		regen = 0x4000;
		vram_pages = 2;
	} else if(regen > 0x1000) {
		regen = 0x2000;
		vram_pages = 4;
	} else {
		regen = 0x1000;
		vram_pages = 8;
	}
	
	*(UINT16 *)(mem + 0x400) = 0x3f8; // com1 port address
	*(UINT16 *)(mem + 0x402) = 0x2f8; // com2 port address
	*(UINT16 *)(mem + 0x404) = 0x3e8; // com3 port address
	*(UINT16 *)(mem + 0x406) = 0x2e8; // com4 port address
	*(UINT16 *)(mem + 0x408) = 0x378; // lpt1 port address
	*(UINT16 *)(mem + 0x40a) = 0x278; // lpt2 port address
	*(UINT16 *)(mem + 0x40c) = 0x3bc; // lpt3 port address
#ifdef EXT_BIOS_TOP
	*(UINT16 *)(mem + 0x40e) = EXT_BIOS_TOP >> 4;
#endif
	*(UINT16 *)(mem + 0x410) = msdos_get_equipment();
	*(UINT16 *)(mem + 0x413) = MEMORY_END >> 10;
	*(UINT16 *)(mem + 0x41a) = 0x1e;
	*(UINT16 *)(mem + 0x41c) = 0x1e;
	if(video_card_type == VIDEO_CARD_MDA) {
		*(UINT8  *)(mem + 0x449) = 0x07; // MDA Text Mode
	} else {
		*(UINT8  *)(mem + 0x449) = 0x03; // CGA Text Mode
	}
	*(UINT16 *)(mem + 0x44a) = csbi.dwSize.X;
	*(UINT16 *)(mem + 0x44c) = regen;
	*(UINT16 *)(mem + 0x44e) = 0;
	*(UINT8  *)(mem + 0x450) = csbi.dwCursorPosition.X;
	*(UINT8  *)(mem + 0x451) = csbi.dwCursorPosition.Y - scr_top;
	*(UINT8  *)(mem + 0x460) = 7;
	*(UINT8  *)(mem + 0x461) = 7;
	*(UINT8  *)(mem + 0x462) = 0;
	if(video_card_type == VIDEO_CARD_MDA) {
		*(UINT16 *)(mem + 0x463) = 0x3b4; // MDA
	} else {
		*(UINT16 *)(mem + 0x463) = 0x3d4; // CGA/EGA/VGA
	}
	*(UINT8  *)(mem + 0x465) = 0x09;
	*(UINT32 *)(mem + 0x46c) = get_ticks_since_midnight();
	*(UINT16 *)(mem + 0x472) = 0x4321; // preserve memory in cpu reset
	*(UINT8  *)(mem + 0x475) = msdos_get_total_hard_drives();
	*(UINT8  *)(mem + 0x478) = 1; // lpt1 timeout
	*(UINT8  *)(mem + 0x479) = 1; // lpt2 timeout
	*(UINT8  *)(mem + 0x47a) = 1; // lpt3 timeout
	*(UINT8  *)(mem + 0x47c) = 1; // com1 timeout
	*(UINT8  *)(mem + 0x47d) = 1; // com2 timeout
	*(UINT8  *)(mem + 0x47e) = 1; // com3 timeout
	*(UINT8  *)(mem + 0x47f) = 1; // com4 timeout
	*(UINT16 *)(mem + 0x480) = 0x1e;
	*(UINT16 *)(mem + 0x482) = 0x3e;
	*(UINT8  *)(mem + 0x484) = csbi.srWindow.Bottom - csbi.srWindow.Top;
	*(UINT16 *)(mem + 0x485) = font_height;
	*(UINT8  *)(mem + 0x487) = 0x60;
	if(video_card_type >= VIDEO_CARD_EGA) {
		*(UINT8  *)(mem + 0x488) = 0xf9; // EGA/VGA
	}
	*(UINT8  *)(mem + 0x489) = 0x10; // 400 line mode
	*(UINT8  *)(mem + 0x496) = 0x10; // enhanced keyboard installed
	// put ROM configuration table for INT 15h, AH=C0h (Get Configuration) in reserved area
	*(UINT16 *)(mem + 0x4ac + 0) = 0x0a; // number of bytes following
	*(UINT8  *)(mem + 0x4ac + 2) = 0xfc; // model: PC/AT
	*(UINT8  *)(mem + 0x4ac + 3) = 0x00; // submodel: PC/AT
	*(UINT8  *)(mem + 0x4ac + 5) = 0x60; // 2nd PIC, RTC
	*(UINT32 *)(mem + 0x4ac + 6) = 0x40; // int 16/ah=09h
#ifdef EXT_BIOS_TOP
	*(UINT16 *)(mem + EXT_BIOS_TOP) = 1;
#endif
	
	// initial screen
	SMALL_RECT rect;
	SET_RECT(rect, 0, csbi.srWindow.Top, csbi.dwSize.X - 1, csbi.srWindow.Bottom);
	ReadConsoleOutputA(hConOut, scr_buf, scr_buf_size, scr_buf_pos, &rect);
	for(int y = 0, ofs1 = TEXT_VRAM_TOP, ofs2 = SHADOW_BUF_TOP; y < scr_height; y++) {
		for(int x = 0; x < scr_width; x++) {
			mem[ofs1++] = mem[ofs2++] = SCR_BUF(y,x).Char.AsciiChar;
			mem[ofs1++] = mem[ofs2++] = SCR_BUF(y,x).Attributes;
		}
	}
	
	// init MCB
	MEMORY_TOP = SFT_TOP + SFT_SIZE;
	int seg = MEMORY_TOP >> 4;
	
	// iret table
	// note: int 2eh vector should address the routine in command.com,
	// and some softwares invite (int 2eh vector segment) - 1 must address the MCB of command.com.
	// so move iret table into allocated memory block
	// http://www5c.biglobe.ne.jp/~ecb/assembler2/2_6.html
	msdos_mcb_create(seg++, 'M', PSP_SYSTEM, (IRET_SIZE + 5 * 128 + 16) >> 4);
	IRET_TOP = seg << 4;
	seg += (IRET_SIZE + 5 * 128 + 16) >> 4;
	memset(mem + IRET_TOP, 0xcf, IRET_SIZE); // iret
	
	// note: SO1 checks int 21h vector and if it aims iret (CFh)
	// it is recognized SO1 is not running on MS-DOS environment
	for(int i = 0; i < 128; i++) {
		// jmp far (IRET_TOP >> 4):(interrupt number)
		*(UINT8  *)(mem + IRET_TOP + IRET_SIZE + 5 * i + 0) = 0xea;
		*(UINT16 *)(mem + IRET_TOP + IRET_SIZE + 5 * i + 1) = i;
		*(UINT16 *)(mem + IRET_TOP + IRET_SIZE + 5 * i + 3) = IRET_TOP >> 4;
	}
	
	// VCPI entry point, must be within 64K of IRET_TOP
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 0] = 0x9c;	// pushf
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 1] = 0x0e;	// push cs
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 2] = 0xe8;	// call 42h
	UINT32 offset = (UINT32)(0x42 - (IRET_SIZE + 5 * 128 + 7));
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 3] = offset;
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 4] = offset >> 8;
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 5] = offset >> 16;
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 6] = offset >> 24;
	mem[IRET_TOP + IRET_SIZE + 5 * 128 + 7] = 0xcb;	// retf
	
#ifdef SUPPORT_FOSSIL
	// dummy FOSSIL device
	msdos_mcb_create(seg++, 'M', PSP_SYSTEM, FOSSIL_SIZE >> 4);
	FOSSIL_TOP = seg << 4;
	seg += FOSSIL_SIZE >> 4;
#endif
	
	// dummy ATOK5 device
	msdos_mcb_create(seg++, 'M', PSP_SYSTEM, ATOK_SIZE >> 4);
	ATOK_TOP = seg << 4;
	seg += ATOK_SIZE >> 4;
	
	// dummy XMS/EMS device
	msdos_mcb_create(seg++, 'M', PSP_SYSTEM, XMS_SIZE >> 4);
	XMS_TOP = seg << 4;
	seg += XMS_SIZE >> 4;
	
	// environment
	int env_seg = seg + 1;
	int ofs = 0;
#if 0
	char env_append[ENV_SIZE];
	char env_msdos_path[ENV_SIZE];
	char env_path[ENV_SIZE];
	wchar_t wc_path[ENV_SIZE];
#else
	char *env_append = (char *)(file_buffer + ofs);
	ofs += ENV_SIZE;
	char *env_msdos_path = (char *)(file_buffer + ofs);
	ofs += ENV_SIZE;
	char *env_path = (char *)(file_buffer + ofs), path_added = 0;
	ofs += ENV_SIZE;
	wchar_t *wc_path = (wchar_t *)(file_buffer + ofs);
	ofs += sizeof(wchar_t) * ENV_SIZE;
	assert(ofs <= sizeof(file_buffer));
	ofs = 0;
#endif
	char append_added = 0;
	char comspec_added = 0;
	char lastdrive_added = 0;
	char prompt_added = 0;
	char env_temp[MAX_PATH], temp_added = 0, tmp_added = 0;
	char tz_added = 0;
	const char *path, *short_path;
	
	env_append[0] = env_msdos_path[0] = env_path[0] = '\0';
	
	if(GetEnvironmentVariableW(L"MSDOS_APPEND", wc_path, ENV_SIZE) != 0)  {
		if((short_path = msdos_get_multiple_short_path(wc_path)) != NULL && short_path[0] != '\0') {
			my_strcpy_s(env_append, ENV_SIZE, short_path);
		}
	}
	if(GetEnvironmentVariableW(L"APPEND", wc_path, ENV_SIZE) != 0)  {
		if((short_path = msdos_get_multiple_short_path(wc_path)) != NULL && short_path[0] != '\0') {
			if(env_append[0] != '\0') {
				my_strcat_s(env_append, ENV_SIZE, ";");
			}
			my_strcat_s(env_append, ENV_SIZE, short_path);
		}
	}
	if(GetEnvironmentVariableW(L"MSDOS_PATH", wc_path, ENV_SIZE) != 0)  {
		if((short_path = msdos_get_multiple_short_path(wc_path)) != NULL && short_path[0] != '\0') {
			my_strcpy_s(env_msdos_path, ENV_SIZE, short_path);
			my_strcpy_s(env_path, ENV_SIZE, short_path);
		}
	}
	if(!(msdos_path_only && env_path[0] != '\0') && GetEnvironmentVariableW(L"PATH", wc_path, ENV_SIZE) != 0)  {
		if((short_path = msdos_get_multiple_short_path(wc_path)) != NULL && short_path[0] != '\0') {
			if(env_path[0] != '\0') {
				my_strcat_s(env_path, ENV_SIZE, ";");
			}
			my_strcat_s(env_path, ENV_SIZE, short_path);
		}
	}
	
	char *command_com = "COMMAND.COM", *opt_c = "/C";
	int argc_tmp = 0;
	char *argv_tmp[64] = {0};
	
	if(msdos_search_command_file(argv[0], env_path, env_temp, true)) {
		if(check_file_extension(env_temp, ".BAT")) {
			argv_tmp[0] = command_com;
			argv_tmp[1] = opt_c;
			argc_tmp = 2;
		}
	}
	for(int i = 0; i < argc && argc_tmp < 64; i++, argc_tmp++) {
		argv_tmp[argc_tmp] = argv[i];
	}
	env_temp[0] = '\0';
	
	if((path = msdos_search_command_com(argv_tmp[0], env_path)) != NULL) {
		if((short_path = msdos_short_path(path)) != NULL && short_path[0] != '\0') {
			my_strcpy_s(comspec_path, sizeof(comspec_path), short_path);
			my_strcpy_s(env_temp, sizeof(env_temp), comspec_path);
		}
	}
	if(GetEnvironmentVariableW(L"MSDOS_COMSPEC", wc_path, ENV_SIZE) != 0 && _waccess(wc_path, 0) == 0)  {
		if((short_path = msdos_short_path(wc_path)) != NULL && short_path[0] != '\0') {
			my_strcpy_s(comspec_path, sizeof(comspec_path), short_path);
		}
	}
	if(_stricmp(msdos_file_name(argv_tmp[0]), "COMMAND.COM") == 0 || _stricmp(msdos_file_name(argv_tmp[0]), "COMMAND") == 0) {
		if(env_temp[0]) {
			my_strcpy_s(comspec_path, sizeof(comspec_path), env_temp);
		}
		if(!dos_version_specified && my_access(comspec_path, 0) == 0) {
			int fd = my_open(path, _O_RDONLY | _O_BINARY);
			if(fd != -1) {
				_lseek(fd, 0, SEEK_END);
				int length = _tell(fd);
				char *buffer = (char *)malloc(length);
				_lseek(fd, 0, SEEK_SET);
				length = _read(fd, buffer, length);
				_close(fd);
				const char *buffer_end = buffer + length;
				for(int p = 0; p < length; p++) {
					const BYTE version_kana[] = {
						0xCA,0xDE,0xB0,0xBC,0xDE,0xAE,0xDD,0x20
					};
					char *s = buffer + p;
					bool found = false;
					if(strncmp(s, "Microsoft(R) Windows 95", 23) == 0) {
						dos_major_version = true_major_version = 7;
						dos_minor_version = true_minor_version = 0;
						break;
					} else if(strncmp(s, "Microsoft(R) Windows 98", 23) == 0) {
						dos_major_version = true_major_version = 7;
						dos_minor_version = true_minor_version = 10;
						break;
					} else if(strncmp(s, "Microsoft(R) Windows Millennium", 31) == 0) {
						dos_major_version = true_major_version = 8;
						dos_minor_version = true_minor_version = 0;
						break;
					} else if(strncmp(s, "Microsoft(R) Windows NT DOS", 27) == 0) {
						// Windows NT 4.0
						dos_major_version = true_major_version = 5;
						dos_minor_version = 0;
						true_minor_version = 50;
						break;
					} else if(strncmp(s, "Microsoft(R) Windows DOS", 24) == 0) {
						// Windows 2000, XP
						dos_major_version = true_major_version = 5;
						dos_minor_version = 0;
						true_minor_version = 50;
						break;
					} else if(strncmp(s, "MS-DOS", 6) == 0) {
						s += 6;
						if(strncmp(s, "(R)", 3) == 0) {
							s += 3;
						}
						if(strncmp(s, " ROM", 4) == 0) {
							s += 4;
						}
						if((*s++) == ' ') {
							if(*s == ' ') s++;
							if(strncmp(s, "Ver", 3) == 0 || strncmp(s, "ver", 3) == 0) {
								while(s < buffer_end && (*s++) != ' ');
								found = true;
							} else if(memcmp(s, version_kana, sizeof(version_kana)) == 0) {
								s += sizeof(version_kana);
								found = true;
							}
							if(found && strncmp(s, "6.21", 4) == 0) {
								// MS-DOS Version 6.21
								dos_major_version = true_major_version = 6;
								dos_minor_version = true_minor_version = 20;
								break;
							}
						}
					} else if(strncmp(s, "IBM Personal Computer DOS\r\nVer", 30) == 0) {
						s += 30;
						while(s < buffer_end && (*s++) != ' ');
						if(strncmp(s, "3.22", 4) == 0) {
							// IBM JX PC-DOS Version 3.22
							dos_major_version = true_major_version = 3;
							dos_minor_version = true_minor_version = 20;
							break;
						}
						if(*s == 'H' || *s == 'J' || *s == 'K' || *s == 'P' || *s == 'T') s++;
						found = true;
					} else if(strncmp(s, "IBM DOS Ver", 11) == 0) {
						s += 11;
						while(s < buffer_end && (*s++) != ' ');
						if(*s == 'H' || *s == 'J' || *s == 'K' || *s == 'P' || *s == 'T') s++;
						found = true;
					} else if(strncmp(s, "PC DOS Ver", 10) == 0) {
						s += 10;
						while(s < buffer_end && (*s++) != ' ');
						if(*s == 'H' || *s == 'J' || *s == 'K' || *s == 'P' || *s == 'T') s++;
						if(strncmp(s, "6.10", 4) == 0) {
							// PC-DOS Version 6.10
							dos_major_version = true_major_version = 6;
							dos_minor_version = true_minor_version = 0;
							break;
						}
						found = true;
					} else if(strncmp(s, "Japanese DOS Version ", 21) == 0) {
						s += 21;
						if(strncmp(s, "K3.", 3) == 0) {
							// IBM PS/55 Kanji DOS K3.x
							dos_major_version = true_major_version = 3;
							dos_minor_version = true_minor_version = 20;
							break;
						} else if(strncmp(s, "2.22", 4) == 0) {
							// IBM JX PC-DOS Version 2.22
							dos_major_version = true_major_version = 2;
							dos_minor_version = true_minor_version = 1;
							break;
						}
						if(*s == 'J' || *s == 'K') s++;
						found = true;
					} else if(strncmp(s, "Kanji DOS Version ", 18) == 0) {
						s += 18;
						if(strncmp(s, "K3.", 3) == 0) {
							// IBM 5550 Kanji DOS K3.x
							dos_major_version = true_major_version = 3;
							dos_minor_version = true_minor_version = 20;
						} else if(strncmp(s, "K2.7", 4) == 0) {
							// IBM 5550 Kanji DOS K2.7
							dos_major_version = true_major_version = 2;
							dos_minor_version = true_minor_version = 25;
							break;
						} else if(strncmp(s, "K2.", 3) == 0) {
							// IBM 5550 Kanji DOS K2.6 or prior
							dos_major_version = true_major_version = 2;
							dos_minor_version = true_minor_version = 1;
							break;
						}
						if(*s == 'J' || *s == 'K') s++;
						found = true;
					}
					if(found && *s >= '1' && *s <= '9') {
						dos_major_version = (*s++) - '0';
						dos_minor_version = 0;
						if(*s++ == '.') {
							if(*s >= '0' && *s <= '9') {
								dos_minor_version = ((*s++) - '0') * 10;
								if(*s >= '0' && *s <= '9') {
									dos_minor_version += *s - '0';
								}
							}
						}
						// 4.01 -> 4.00
						if(dos_major_version == 4 && dos_minor_version == 1) {
							dos_minor_version = 0;
						}
						true_major_version = dos_major_version;
						true_minor_version = dos_minor_version;
						break;
					}
				}
				free(buffer);
			}
		}
	}
	env_temp[0] = '\0';
	
	if(GetTempPathW(ENV_SIZE, wc_path) != 0) {
		my_strcpy_s(env_temp, sizeof(env_temp), msdos_short_path(wc_path));
	}
	for(int i = 0; i < 4; i++) {
		static const wchar_t *name[4] = {L"MSDOS_TEMP", L"MSDOS_TMP", L"TEMP", L"TMP"};
		if(GetEnvironmentVariableW(name[i], wc_path, ENV_SIZE) != 0 && _waccess(wc_path, 0) == 0)  {
			if((short_path = msdos_short_path(wc_path)) != NULL && short_path[0] != '\0') {
				my_strcpy_s(env_temp, sizeof(env_temp), short_path);
				break;
			}
		}
	}
	
	for(char **p = envp; p != NULL && *p != NULL; p++) {
		// lower to upper
		char *tmp = *p;
		const char *value = NULL;
		char name[128], name2[130];
		wchar_t wc_name[128];
		
		for(int i = 0; i < 128; i++) {
			if(tmp[i] == '=') {
				value = tmp + i + 1;
				name[i] = '\0';
				my_snprintf(name2, sizeof(name2), ";%s;", name);
				break;
			} else if(tmp[i] >= 'a' && tmp[i] <= 'z') {
				name[i] = (tmp[i] - 'a') + 'A';
			} else {
				name[i] = tmp[i];
			}
		}
		if(value == NULL) {
			continue;
		}
		if(my_strstr(";MSDOS_APPEND;MSDOS_COMSPEC;MSDOS_LASTDRIVE;MSDOS_TEMP;MSDOS_TMP;MSDOS_TZ;", name2) != NULL) {
			// ignore MSDOS_(APPEND/COMSPEC/LASTDRIVE/TEMP/TMP/TZ)
		} else if(standard_env && my_strstr(";APPEND;COMSPEC;COPYCMD;DIRCMD;NO_SEP;LASTDRIVE;MSDOS_PATH;PATH;PROMPT;TEMP;TMP;TZ;", name2) == NULL) {
			// ignore non standard environments
		} else {
			if(strcmp(name, "APPEND") == 0) {
				if(env_append[0] != '\0') {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "APPEND=%s", env_append);
				} else {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "APPEND=%s", msdos_get_multiple_short_path(value));
				}
				append_added = 1;
			} else if(strcmp(name, "COMSPEC") == 0) {
				sprintf((char *)(mem + (env_seg << 4) + ofs), "COMSPEC=%s", msdos_default_comspec());
				comspec_added = 1;
			} else if(strcmp(name, "LASTDRIVE") == 0) {
				char *env = getenv("MSDOS_LASTDRIVE");
				if(env != NULL) {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "LASTDRIVE=%s", env);
				} else {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "LASTDRIVE=%s", value);
				}
				lastdrive_added = 1;
			} else if(strcmp(name, "MSDOS_PATH") == 0) {
				if(env_msdos_path[0] != '\0') {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "MSDOS_PATH=%s", env_msdos_path);
				} else {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "MSDOS_PATH=%s", msdos_get_multiple_short_path(value));
				}
			} else if(strcmp(name, "PATH") == 0) {
				if(env_path[0] != '\0') {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "PATH=%s", env_path);
				} else {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "PATH=%s", msdos_get_multiple_short_path(value));
				}
				path_added = 1;
			} else if(strcmp(name, "PROMPT") == 0) {
				sprintf((char *)(mem + (env_seg << 4) + ofs), "PROMPT=%s", value);
				prompt_added = 1;
			} else if(strcmp(name, "TEMP") == 0) {
				if(env_temp[0] != '\0') {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "TEMP=%s", env_temp);
				} else {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "TEMP=%s", msdos_short_path(value));
				}
				temp_added = 1;
			} else if(strcmp(name, "TMP") == 0) {
				if(env_temp[0] != '\0') {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "TMP=%s", env_temp);
				} else {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "TMP=%s", msdos_short_path(value));
				}
				tmp_added = 1;
			} else if(strcmp(name, "TZ") == 0) {
				char *env = getenv("MSDOS_TZ");
				if(env != NULL) {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "TZ=%s", env);
				} else {
					sprintf((char *)(mem + (env_seg << 4) + ofs), "TZ=%s", value);
				}
				tz_added = 1;
			} else if(((value[0] >= 'A' && value[0] <= 'Z') || (value[0] >= 'a' && value[0] <= 'z')) && value[1] == ':' && value[2] == '\\') {
				// may be single/multiple absolute path
				MultiByteToWideChar(CP_OEMCP, 0, name, -1, wc_name, 128);
				if(GetEnvironmentVariableW(wc_name, wc_path, ENV_SIZE) != 0) {
					if((short_path = msdos_get_multiple_short_path(wc_path, false)) != NULL && short_path[0] != '\0') {
						value = short_path;
					}
				}
				sprintf((char *)(mem + (env_seg << 4) + ofs), "%s=%s", name, value);
			} else {
				sprintf((char *)(mem + (env_seg << 4) + ofs), "%s=%s", name, value);
			}
			int len = (int)strlen((char *)(mem + (env_seg << 4) + ofs));
			if(ofs + len + 1 + (2 + (8 + 1 + 3)) + 2 > env_size) {
				fatalerror("too many environments\n");
			}
			ofs += len + 1;
		}
	}
	if(!append_added && env_append[0] != '\0') {
		#define SET_ENV(name, value) { \
			sprintf((char *)(mem + (env_seg << 4) + ofs), "%s=%s", name, value); \
			int len = (int)strlen((char *)(mem + (env_seg << 4) + ofs)); \
			if(ofs + len + 1 + (2 + (8 + 1 + 3)) + 2 > env_size) { \
				fatalerror("too many environments\n"); \
			} \
			ofs += len + 1; \
		}
		SET_ENV("APPEND", env_append);
	}
	if(!comspec_added) {
		SET_ENV("COMSPEC", msdos_default_comspec());
	}
	if(!lastdrive_added) {
		SET_ENV("LASTDRIVE", "Z");
	}
	if(!path_added) {
		SET_ENV("PATH", env_path);
	}
	if(!prompt_added) {
		SET_ENV("PROMPT", "$P$G");
	}
	if(!temp_added) {
		SET_ENV("TEMP", env_temp);
	}
	if(!tmp_added) {
		SET_ENV("TMP", env_temp);
	}
	if(!tz_added) {
		TIME_ZONE_INFORMATION tzi;
		HKEY hKey, hSubKey;
		char tzi_std_name[64];
		char tz_std[8] = "GMT";
		char tz_dlt[8] = "GST";
		char tz_value[32];
		
		// timezone name from GetTimeZoneInformation may not be english
		bool daylight = (GetTimeZoneInformation(&tzi) != TIME_ZONE_ID_UNKNOWN);
		setlocale(LC_CTYPE, "");
		wcstombs(tzi_std_name, tzi.StandardName, sizeof(tzi_std_name));
		
		// get english timezone name from registry
		if(RegOpenKeyExA(HKEY_LOCAL_MACHINE, "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones", 0, KEY_READ, &hKey) == ERROR_SUCCESS) {
			for(DWORD i = 0; !tz_added; i++) {
				char reg_name[256], sub_key[1024], std_name[256];
				DWORD size;
				FILETIME ftTime;
				LONG result = RegEnumKeyExA(hKey, i, reg_name, &(size = array_length(reg_name)), NULL, NULL, NULL, &ftTime);
				
				if(result == ERROR_SUCCESS) {
					my_snprintf(sub_key, sizeof(sub_key), "SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Time Zones\\%s", reg_name);
					if(RegOpenKeyExA(HKEY_LOCAL_MACHINE, sub_key, 0, KEY_QUERY_VALUE, &hSubKey) == ERROR_SUCCESS) {
						if(RegQueryValueExA(hSubKey, "Std", NULL, NULL, (LPBYTE)std_name, &(size = array_length(std_name))) == ERROR_SUCCESS) {
							// search english timezone name from table
							if(strcmp(std_name, tzi_std_name) == 0) {
								for(int j = 0; j < array_length(tz_table); j++) {
									if(strcmp(reg_name, tz_table[j].name) == 0 && (tz_table[j].lcid == 0 || tz_table[j].lcid == GetUserDefaultLCID())) {
										if(tz_table[j].std != NULL) {
											my_strcpy_s(tz_std, sizeof(tz_std), tz_table[j].std);
										}
										if(tz_table[j].dlt != NULL) {
											my_strcpy_s(tz_dlt, sizeof(tz_dlt), tz_table[j].dlt);
										}
										tz_added = 1;
										break;
									}
								}
							}
						}
						RegCloseKey(hSubKey);
					}
				} else if(result == ERROR_NO_MORE_ITEMS) {
					break;
				}
			}
			RegCloseKey(hKey);
		}
		if((tzi.Bias % 60) != 0) {
			my_snprintf(tz_value, sizeof(tz_value), "%s%ld:%2ld", tz_std, tzi.Bias / 60, abs(tzi.Bias % 60));
		} else {
			my_snprintf(tz_value, sizeof(tz_value), "%s%ld", tz_std, tzi.Bias / 60);
		}
		if(daylight) {
			my_strcat_s(tz_value, sizeof(tz_value), tz_dlt);
		}
		SET_ENV("TZ", tz_value);
		#undef SET_ENV
	}
	msdos_mcb_create(seg++, 'M', PSP_SYSTEM, env_size >> 4);
	seg += (env_size >> 4);
	
	if(true_major_version == 4) {
		// standard / critical error messages
		file_buffer[0] = 0xff;
		file_buffer[1] = 4;
		file_buffer[2] = 0;
		file_buffer[3] = 0;
		for(UINT16 code = 0; code < 192; code++) {
			const char *message = msdos_standard_error_message(code, false);
			if(message) {
				file_buffer[3] += 1;
			}
		}
		ofs = 4 + 4 * file_buffer[3];
		file_buffer[3] = 0;
		for(UINT16 code = 0; code < 192; code++) {
			const char *message = msdos_standard_error_message(code, false);
			if(message) {
				*(UINT16 *)(file_buffer + 4 + 4 * file_buffer[3] + 0) = code;
				*(UINT16 *)(file_buffer + 4 + 4 * file_buffer[3] + 2) = ofs;
				file_buffer[3] += 1;
				*(UINT8  *)(file_buffer + ofs) = (UINT8)strlen(message);
				strcpy((char *)(file_buffer + ofs + 1), message);
				ofs += (int)(1 + strlen(message));
			}
		}
		memset(file_buffer + ofs, 0, 16);
		ofs = (ofs + 15) & ~15;
		
		msdos_mcb_create(seg++, 'M', PSP_SYSTEM, ofs >> 4);
		memcpy(mem + (seg << 4), file_buffer, ofs);
		err_table_seg[0] = err_table_seg[2] = seg;
		err_table_ofs[0] = err_table_ofs[2] = 0;
		seg += (ofs >> 4);
		
		// param error messages
		file_buffer[0] = 0xff;
		file_buffer[1] = 4;
		file_buffer[2] = 0;
		file_buffer[3] = 0;
		for(UINT16 code = 0; code < 16; code++) {
			const char *message = msdos_param_error_message(code, false);
			if(message) {
				file_buffer[3] += 1;
			}
		}
		ofs = 4 + 4 * file_buffer[3];
		file_buffer[3] = 0;
		for(UINT16 code = 0; code < 16; code++) {
			const char *message = msdos_param_error_message(code, false);
			if(message) {
				*(UINT16 *)(file_buffer + 4 + 4 * file_buffer[3] + 0) = code;
				*(UINT16 *)(file_buffer + 4 + 4 * file_buffer[3] + 2) = ofs;
				file_buffer[3] += 1;
				*(UINT8  *)(file_buffer + ofs) = (UINT8)strlen(message);
				strcpy((char *)(file_buffer + ofs + 1), message);
				ofs += (int)(1 + strlen(message));
			}
		}
		memset(file_buffer + ofs, 0, 16);
		ofs = (ofs + 15) & ~15;
		
		msdos_mcb_create(seg++, 'M', PSP_SYSTEM, ofs >> 4);
		memcpy(mem + (seg << 4), file_buffer, ofs);
		err_table_seg[1] = seg;
		err_table_ofs[1] = 0;
		seg += (ofs >> 4);
	}
	
	// PSP of the root shell: as in DOS, its memory block belongs to it (not
	// to DOS, owner 0008h), so a shell such as 4DOS that the player starts
	// finds a shell below it and does not take itself for the root shell,
	// which may not exit ("Attempt to exit from root shell")
	char prog_name[9], *dot;
	my_strcpy_s(prog_name, sizeof(prog_name), msdos_file_name(argv_tmp[0]));
	if((dot = my_strchr(prog_name, '.')) != NULL) {
		*dot = '\0';
	}
	my_strupr(prog_name);
	msdos_mcb_create(seg, 'M', seg + 1, PSP_SIZE >> 4, prog_name);
	seg++;
	current_psp = seg;
	psp_t *psp = msdos_psp_create(seg, seg + (PSP_SIZE >> 4), -1, env_seg);
	psp->parent_psp = current_psp;
	seg += (PSP_SIZE >> 4);
	
	// first free MCB in conventional memory
	msdos_mcb_create(seg, 'M', 0, (MEMORY_END >> 4) - seg - 2);
	first_mcb = seg;
	
	// dummy MCB to link to UMB
#if 0
	msdos_mcb_create((MEMORY_END >> 4) - 1, 'M', PSP_SYSTEM, (UMB_TOP >> 4) - (MEMORY_END >> 4), "SC"); // link UMB
#else
	msdos_mcb_create((MEMORY_END >> 4) - 1, 'Z', PSP_SYSTEM, 0, "SC"); // unlink UMB
#endif
	
	// first MCB in upper memory block
	msdos_mcb_create(UMB_TOP >> 4, 'M', PSP_SYSTEM, 0);
	// DESQview expects there to be more than one MCB in the UMB and the last to be the largest
	msdos_mcb_create((UMB_TOP >> 4) + 1, 'Z', 0, (UMB_END >> 4) - (UMB_TOP >> 4) - 2);
	
#ifdef SUPPORT_HMA
	// first free MCB in HMA
	msdos_hma_mcb_create(0x10, 0, 0xffe0, 0);
#endif
	
	// interrupt vector
	for(int i = 0; i < 256; i++) {
		// 00-07: CPU exception handler
		// 08-0F: IRQ 0-7
		// 10-1F: PC BIOS
		// 20-3F: MS-DOS system call
		// 70-77: IRQ 8-15
		*(UINT16 *)(mem + 4 * i + 0) = (i <= 0x3f || (i >= 0x70 && i <= 0x77)) ? (IRET_SIZE + 5 * i) : i;
		*(UINT16 *)(mem + 4 * i + 2) = (IRET_TOP >> 4);
	}
	*(UINT16 *)(mem + 4 * 0x08 + 0) = DUMMY_IRQ_SYS_TIMER;	// IRQ 0 (system timer)
	*(UINT16 *)(mem + 4 * 0x08 + 2) = DUMMY_TOP >> 4;
#ifdef SUPPORT_FOSSIL
	*(UINT16 *)(mem + 4 * 0x1c + 0) = 0x000a;		// FOSSIL timer
	*(UINT16 *)(mem + 4 * 0x1c + 2) = FOSSIL_TOP >> 4;
#endif
	*(UINT16 *)(mem + 4 * 0x22 + 0) = 0x0000;		// boot
	*(UINT16 *)(mem + 4 * 0x22 + 2) = 0xffff;
	*(UINT16 *)(mem + 4 * 0x67 + 0) = 0x0012;		// EMS
	*(UINT16 *)(mem + 4 * 0x67 + 2) = XMS_TOP >> 4;
	*(UINT16 *)(mem + 4 * 0x6f + 0) = 0x0012;		// ATOK5
	*(UINT16 *)(mem + 4 * 0x6f + 2) = ATOK_TOP >> 4;
	*(UINT16 *)(mem + 4 * 0x74 + 0) = DUMMY_IRQ_MOUSE;	// IRQ 12 (mouse)
	*(UINT16 *)(mem + 4 * 0x74 + 2) = DUMMY_TOP >> 4;
	for(int i = 0x50; i < 0x60; i++) {		// DESQview wants 0x50-0x58 to point at the same address
		*(UINT16 *)(mem + 4 * i + 0) = 0x0050;	// DOS/4GW wants two vectors pointing to the same address
	}
	*(UINT16 *)(mem + 4 * 0xbf + 0) = 0x0000;	// 123R3 wants a null vector
	*(UINT16 *)(mem + 4 * 0xbf + 2) = 0x0000;
	*(UINT16 *)(mem + 4 * 0xdd + 0) = 0x00dc;	// not to be recognized as NEC PC-9801 series
	
	// dummy devices (NUL -> CON -> ... -> $IBMAIAS -> FP$ATOK6 -> EMMXXXX0)
	static const struct {
		UINT16 attributes;
		const char *dev_name;
	} dummy_devices[] = {
		{0x8013, "CON     "},
		{0x8000, "AUX     "},
		{0xa0c0, "PRN     "},
		{0x8008, "CLOCK$  "},
		{0x8000, "COM1    "},
		{0xa0c0, "LPT1    "},
		{0xa0c0, "LPT2    "},
		{0xa0c0, "LPT3    "},
		{0x8000, "COM2    "},
		{0x8000, "COM3    "},
		{0x8000, "COM4    "},
//		{0xc000, "CONFIG$ "},
		{0xc000, "$IBMAFNT"},
		{0xc000, "$IBMADSP"}, // for Windows 3.1 setup.exe
		{0xc000, "$IBMAIAS"},
	};
	static const UINT8 dummy_device_routine[] = {
		// from NUL device of Windows 98 SE
		// or word ptr ES:[BX+03],0100
		0x26, 0x81, 0x4f, 0x03, 0x00, 0x01,
		// retf
		0xcb,
	};
	device_t *last = NULL;
	for(int i = 0; i < array_length(dummy_devices); i++) {
		device_t *device = (device_t *)(mem + DEVICE_TOP + 22 + 18 * i);
		device->next_driver.w.l = 22 + 18 * (i + 1);
		device->next_driver.w.h = DEVICE_TOP >> 4;
		device->attributes = dummy_devices[i].attributes;
		device->strategy = DEVICE_SIZE - sizeof(dummy_device_routine);
		device->interrupt = DEVICE_SIZE - sizeof(dummy_device_routine) + 6;
		memcpy(device->dev_name, dummy_devices[i].dev_name, 8);
		last = device;
	}
	if(last != NULL) {
		last->next_driver.w.l = 0x0000;
		last->next_driver.w.h = ATOK_TOP >> 4;
	}
	memcpy(mem + DEVICE_TOP + DEVICE_SIZE - sizeof(dummy_device_routine), dummy_device_routine, sizeof(dummy_device_routine));
	
	// dos info
	dos_info_t *dos_info = (dos_info_t *)(mem + DOS_INFO_TOP);
	dos_info->magic_word = 1;
	dos_info->first_mcb = MEMORY_TOP >> 4;
	dos_info->first_dpb.w.l = 0;
	dos_info->first_dpb.w.h = DPB_TOP >> 4;
	dos_info->first_sft.w.l = 0;
	dos_info->first_sft.w.h = SFT_TOP >> 4;
	dos_info->clock_device.w.l = 22 + 18 * 3;	// CLOCK$ is the 4th device in IO.SYS
	dos_info->clock_device.w.h = DEVICE_TOP >> 4;
	dos_info->con_device.w.l = 22 + 18 * 0;		// CON is the 1st device in IO.SYS
	dos_info->con_device.w.h = DEVICE_TOP >> 4;
	dos_info->max_sector_len = 512;
	dos_info->disk_buf_info.w.l = offsetof(dos_info_t, disk_buf_heads);
	dos_info->disk_buf_info.w.h = DOS_INFO_TOP >> 4;
	dos_info->cds.w.l = 0;
	dos_info->cds.w.h = CDS_TOP >> 4;
	dos_info->fcb_table.w.l = 0;
	dos_info->fcb_table.w.h = FCB_TABLE_TOP >> 4;
	dos_info->last_drive = 'Z' - 'A' + 1;
	dos_info->buffers_x = 20;
	dos_info->buffers_y = 0;
	dos_info->boot_drive = 'C' - 'A' + 1;
	dos_info->nul_device.next_driver.w.l = 22;
	dos_info->nul_device.next_driver.w.h = DEVICE_TOP >> 4;
	dos_info->nul_device.attributes = 0x8004;
	dos_info->nul_device.strategy = DOS_INFO_SIZE - sizeof(dummy_device_routine);
	dos_info->nul_device.interrupt = DOS_INFO_SIZE - sizeof(dummy_device_routine) + 6;
	memcpy(dos_info->nul_device.dev_name, "NUL     ", 8);
	dos_info->disk_buf_heads.w.l = 0;
	dos_info->disk_buf_heads.w.h = DISK_BUF_TOP >> 4;
	dos_info->umb_linked = (((mcb_t *)(mem + MEMORY_END - 16))->mz == 'M' ? 0x01 : 0x00);
	dos_info->first_umb_fcb = UMB_TOP >> 4;
	dos_info->first_mcb_2 = MEMORY_TOP >> 4;
	memcpy(mem + DOS_INFO_TOP + DOS_INFO_SIZE - sizeof(dummy_device_routine), dummy_device_routine, sizeof(dummy_device_routine));
	
	char *env;
	if((env = getenv("LASTDRIVE")) != NULL) {
		if(env[0] >= 'A' && env[0] <= 'Z') {
			dos_info->last_drive = env[0] - 'A' + 1;
		} else if(env[0] >= 'a' && env[0] <= 'z') {
			dos_info->last_drive = env[0] - 'a' + 1;
		}
	}
	if((env = getenv("windir")) != NULL) {
		if(env[0] >= 'A' && env[0] <= 'Z') {
			dos_info->boot_drive = env[0] - 'A' + 1;
		} else if(env[0] >= 'a' && env[0] <= 'z') {
			dos_info->boot_drive = env[0] - 'a' + 1;
		}
	}
#if defined(HAS_I386)
	dos_info->i386_or_later = 1;
#else
	dos_info->i386_or_later = 0;
#endif
	dos_info->ext_mem_size = (min(MAX_MEM, 0x4000000) - 0x100000) >> 10;
	
#ifdef SUPPORT_FOSSIL
	// FOSSIL (int 1ch)
	mem[FOSSIL_TOP + 0x06] = 0x54;
	mem[FOSSIL_TOP + 0x07] = 0x19;
	mem[FOSSIL_TOP + 0x08] = 0x1b;
	mem[FOSSIL_TOP + 0x09] = 0x05;
	mem[FOSSIL_TOP + 0x0a] = mem[FOSSIL_TOP + 0x0b] = mem[FOSSIL_TOP + 0x0c] = mem[FOSSIL_TOP + 0x0d] = mem[FOSSIL_TOP + 0x0e] = 0x90; // nop
	mem[FOSSIL_TOP + 0x0f] = mem[FOSSIL_TOP + 0x10] = mem[FOSSIL_TOP + 0x11] = mem[FOSSIL_TOP + 0x12] = mem[FOSSIL_TOP + 0x13] = 0x90;
	mem[FOSSIL_TOP + 0x14] = mem[FOSSIL_TOP + 0x15] = mem[FOSSIL_TOP + 0x16] = mem[FOSSIL_TOP + 0x17] = mem[FOSSIL_TOP + 0x18] = 0x90;
	mem[FOSSIL_TOP + 0x19] = mem[FOSSIL_TOP + 0x1a] = mem[FOSSIL_TOP + 0x1b] = mem[FOSSIL_TOP + 0x1c] = mem[FOSSIL_TOP + 0x1d] = 0x90;
	mem[FOSSIL_TOP + 0x1e] = 0xcf; // iret
	sprintf((char *)(mem + FOSSIL_TOP + 0x1f), "FOSSIL Rev.5");
#endif
	
	// ATOK5 (int 6fh)
	device_t *atok_device = (device_t *)(mem + ATOK_TOP);
	if(support_ems) {
		atok_device->next_driver.w.l = 0x0000;
		atok_device->next_driver.w.h = XMS_TOP >> 4;
	} else {
		atok_device->next_driver.w.l = 0xffff;
		atok_device->next_driver.w.h = 0xffff;
	}
	atok_device->attributes = 0xc000;
	atok_device->strategy = ATOK_SIZE - sizeof(dummy_device_routine);
	atok_device->interrupt = ATOK_SIZE - sizeof(dummy_device_routine) + 6;
	memcpy(atok_device->dev_name, "FP$ATOK6", 8);
	
	mem[ATOK_TOP + 0x12] = 0xcd;	// int 4Ch (dummy)
	mem[ATOK_TOP + 0x13] = 0x4c;
	mem[ATOK_TOP + 0x14] = 0xcf;	// iret
	memcpy(mem + ATOK_TOP + 0x15, "ATOK", 4);
	memcpy(mem + ATOK_TOP + ATOK_SIZE - sizeof(dummy_device_routine), dummy_device_routine, sizeof(dummy_device_routine));
	
	// EMS (int 67h) and XMS
	if(support_ems) {
		device_t *xms_device = (device_t *)(mem + XMS_TOP);
		xms_device->next_driver.w.l = 0xffff;
		xms_device->next_driver.w.h = 0xffff;
		xms_device->attributes = 0xc000;
		xms_device->strategy = XMS_SIZE - sizeof(dummy_device_routine);
		xms_device->interrupt = XMS_SIZE - sizeof(dummy_device_routine) + 6;
		memcpy(xms_device->dev_name, "EMMXXXX0", 8);
		
		mem[XMS_TOP + 0x12] = 0xcd;	// int 42h (dummy)
		mem[XMS_TOP + 0x13] = 0x42;
		mem[XMS_TOP + 0x14] = 0xcf;	// iret
	} else {
		mem[XMS_TOP + 0x12] = 0xcf;	// iret 
	}
#ifdef SUPPORT_XMS
	if(support_xms) {
		mem[XMS_TOP + 0x15] = 0xcd;	// int 43h (dummy)
		mem[XMS_TOP + 0x16] = 0x43;
		mem[XMS_TOP + 0x17] = 0xcb;	// retf
	} else
#endif
	mem[XMS_TOP + 0x15] = 0xcb;	// retf
	memcpy(mem + XMS_TOP + XMS_SIZE - sizeof(dummy_device_routine), dummy_device_routine, sizeof(dummy_device_routine));
	
	// init dummy routines
	msdos_dummy_routine_init();
	
	// boot routine
	mem[0xffff0 + 0x00] = 0xf4;	// halt to exit MS-DOS Player
#if 1
	mem[0xffff0 + 0x05] = '0';	// rom date (same as DOSBox)
	mem[0xffff0 + 0x06] = '1';
	mem[0xffff0 + 0x07] = '/';
	mem[0xffff0 + 0x08] = '0';
	mem[0xffff0 + 0x09] = '1';
	mem[0xffff0 + 0x0a] = '/';
	mem[0xffff0 + 0x0b] = '9';
	mem[0xffff0 + 0x0c] = '2';
	mem[0xffff0 + 0x0e] = 0xfc;	// machine id (PC/AT)
	mem[0xffff0 + 0x0f] = 0x55;	// signature
#else
	mem[0xffff0 + 0x05] = '0';	// rom date (same as Windows 98 SE)
	mem[0xffff0 + 0x06] = '2';
	mem[0xffff0 + 0x07] = '/';
	mem[0xffff0 + 0x08] = '2';
	mem[0xffff0 + 0x09] = '2';
	mem[0xffff0 + 0x0a] = '/';
	mem[0xffff0 + 0x0b] = '0';
	mem[0xffff0 + 0x0c] = '6';
	mem[0xffff0 + 0x0e] = 0xfc;	// machine id (PC/AT)
	mem[0xffff0 + 0x0f] = 0x00;
#endif
	
	// param block
	// + 0: param block (22bytes)
	// +24: FCB1 (16bytes)
	// +40: FCB2 (16bytes)
	// +56: command tail (128bytes)
	param_block_t *param = (param_block_t *)(mem + WORK_TOP);
	param->env_seg = 0;
	param->cmd_line.w.l = 56;
	param->cmd_line.w.h = (WORK_TOP >> 4);
	param->fcb1.w.l = 24;
	param->fcb1.w.h = (WORK_TOP >> 4);
	param->fcb2.w.l = 40;
	param->fcb2.w.h = (WORK_TOP >> 4);
	
	for(int i = 0, tmp_ofs = 24; i < 2; i++, tmp_ofs += 16) {
		fcb_t *fcb = (fcb_t *)(mem + WORK_TOP + tmp_ofs);
		if(i + 1 < argc_tmp) {
			msdos_init_fcb_in_psp(fcb, argv_tmp[i + 1]);
		} else {
			msdos_init_fcb_in_psp(fcb, NULL);
		}
	}
	
	cmd_line_t *cmd_line = (cmd_line_t *)(mem + WORK_TOP + 56);
	if(argc_tmp > 1) {
		if(my_strchr(argv_tmp[1], ' ')) {
			my_snprintf(cmd_line->cmd, sizeof(cmd_line->cmd), " \"%s\"", argv_tmp[1]);
		} else {
			my_snprintf(cmd_line->cmd, sizeof(cmd_line->cmd), " %s", argv_tmp[1]);
		}
		for(int i = 2; i < argc_tmp; i++) {
			char tmp[128];
			if(my_strchr(argv_tmp[i], ' ')) {
				my_snprintf(tmp, sizeof(tmp), "%s \"%s\"", cmd_line->cmd, argv_tmp[i]);
			} else {
				my_snprintf(tmp, sizeof(tmp), "%s %s", cmd_line->cmd, argv_tmp[i]);
			}
			my_strcpy_s(cmd_line->cmd, sizeof(cmd_line->cmd), tmp);
		}
		cmd_line->len = (UINT8)strlen(cmd_line->cmd);
	} else {
		cmd_line->len = 0;
	}
	cmd_line->cmd[cmd_line->len] = 0x0d;
	
	// system file table, dosbox gets away with showing more entries than the table actually has
	*(UINT32 *)(mem + SFT_TOP + 0) = 0xffffffff;
	*(UINT16 *)(mem + SFT_TOP + 4) = max_files;
	
	// disk buffer header (from DOSBox)
	*(UINT16 *)(mem + DISK_BUF_TOP +  0) = 0xffff;		// forward ptr
	*(UINT16 *)(mem + DISK_BUF_TOP +  2) = 0xffff;		// backward ptr
	*(UINT8  *)(mem + DISK_BUF_TOP +  4) = 0xff;		// not in use
	*(UINT8  *)(mem + DISK_BUF_TOP + 10) = 0x01;		// number of FATs
	*(UINT32 *)(mem + DISK_BUF_TOP + 13) = 0xffffffff;	// pointer to DPB
	
	// FCB table
	*(UINT32 *)(mem + FCB_TABLE_TOP + 0) = 0xffffffff;
	*(UINT16 *)(mem + FCB_TABLE_TOP + 4) = 0;
	
	// drive parameter block
	for(int i = 0; i < 2; i++) {
		// may be a floppy drive
		cds_t *cds = (cds_t *)(mem + CDS_TOP + sizeof(cds_t) * i);
		my_snprintf(cds->path_name, sizeof(cds->path_name), "%c:\\", 'A' + i);
		cds->drive_attrib = 0x4000;	// physical drive
		cds->dpb_ptr.w.l = (UINT16)(sizeof(dpb_t) * i);
		cds->dpb_ptr.w.h = DPB_TOP >> 4;
		cds->word_1 = cds->word_2 = cds->word_3 = 0xffff;
		cds->bs_offset = 2;
		
		dpb_t *dpb = (dpb_t *)(mem + DPB_TOP + sizeof(dpb_t) * i);
		dpb->drive_num = i;
		dpb->unit_num = i;
		dpb->next_dpb_ofs = /*(i == 25) ? 0xffff : */(UINT16)(sizeof(dpb_t) * (i + 1));
		dpb->next_dpb_seg = /*(i == 25) ? 0xffff : */DPB_TOP >> 4;
	}
	for(int i = 2; i < 26; i++) {
		if(msdos_cds_update(i) && (_getdrive() - 1) == i) {
			// make sure the dcwd env var is set
			cds_t *cds = (cds_t *)(mem + CDS_TOP + sizeof(cds_t) * i);
			my_chdir(cds->path_name);
		}
		UINT16 tmp_seg, tmp_ofs;
		msdos_drive_param_block_update(i, &tmp_seg, &tmp_ofs, 1);
	}
	
	// load device drivers specified with -ld
	load_devices(devices_to_load, env_seg);
	
#if defined(HAS_I286) || defined(HAS_I386)
	// -dpmi: start the DPMI host; the command starts when it is resident
	if(load_dpmi_host) {
		msdos_start_dpmi_host(argv_tmp[0], param);
		retval = 0;
		return(0);
	}
#endif
	
	// execute command
	try {
		if(msdos_process_exec(argv_tmp[0], param, 0, true)) {
			fatalerror("'%s' not found\n", argv_tmp[0]);
		}
	} catch(...) {
		// we should not reach here :-(
		fatalerror("failed to start '%s' because of unexpected exeption\n", argv_tmp[0]);
	}
	retval = 0;
	return(0);
}

#define remove_std_file(path) { \
	int fd = my_open(path, _O_RDONLY | _O_BINARY); \
	if(fd != -1) { \
		_lseek(fd, 0, SEEK_END); \
		int size = _tell(fd); \
		_close(fd); \
		if(size == 0) { \
			my_remove(path); \
		} \
	} \
}

void msdos_finish()
{
	for(int i = 0; i < MAX_FILES; i++) {
		if(file_handler[i].valid) {
			_close(i);
		}
	}
#ifdef MAP_AUX_DEVICE_TO_FILE
	remove_std_file("stdaux.txt");
#endif
#ifdef SUPPORT_XMS
	msdos_xms_finish();
#endif
#ifdef SUPPORT_VDD
	vdd_finish();
#endif
	msdos_dbcs_table_finish();
}

/* ----------------------------------------------------------------------------
	PC/AT hardware emulation
---------------------------------------------------------------------------- */

void hardware_init()
{
	CPU_INIT();
	CPU_RESET();
	CPU_SET_I_FLAG(1);
#if defined(HAS_I386)
	cpu_type = (CPU_EDX >> 8) & 0x0f;
	cpu_step = (CPU_EDX >> 0) & 0x0f;
#elif defined(HAS_I286)
	cpu_type = 2;
	cpu_step = 1;
#elif defined(HAS_I186) || defined(HAS_V30)
	cpu_type = 1;
#endif
	CPU_A20_LINE(0);
	
	ems_init();
	dma_init();
	pic_init();
	pio_init();
#ifdef PIT_ALWAYS_RUNNING
	pit_init();
#else
	pit_active = 0;
#endif
	sio_init();
	cmos_init();
	kbd_init();
	beep_init();
}

void hardware_finish()
{
	CPU_FINISH();
	ems_finish();
	pio_finish();
	sio_finish();
	beep_finish();
}

void hardware_release()
{
	// release hardware resources when this program will be terminated abnormally
#ifdef EXPORT_DEBUG_TO_FILE
	if(fp_debug_log != NULL) {
		fclose(fp_debug_log);
		fp_debug_log = NULL;
	}
#endif
	CPU_RELEASE();
	ems_release();
	pio_release();
	sio_release();
	beep_release();
}

void hardware_run()
{
#ifdef EXPORT_DEBUG_TO_FILE
	// open debug log file after msdos_init() is done not to use the standard file handlers
	fp_debug_log = fopen("debug.log", "w");
#endif
	idle_ops = update_ops = 0;
	msdos_stat = 0;
//	DWORD t = timeGetTime();
	while(!msdos_stat) {
#if 1
		while(!msdos_stat && update_ops < UPDATE_OPS) {
#if defined(USE_DEBUGGER) && defined(ENABLE_DEBUG_LOG)
			if(debug_trace && fp_debug_log != NULL) {
				char buffer[256];
				debugger_dasm(buffer, 256, CPU_GET_NEXT_PC(), CPU_EIP);
				fprintf(fp_debug_log, "%x:%x %s\n", CPU_CS, CPU_EIP, buffer);
			}
#endif
			CPU_EXECUTE();
			if(CPU_EIP_CHANGED) {
				idle_ops++;
			}
			update_ops++;
		}
		if(msdos_stat & REQ_SYSCALL) {
			msdos_stat &= ~REQ_SYSCALL;
			msdos_syscall(msdos_int_num);
		}
		if(update_ops >= UPDATE_OPS) {
			update_ops = 0;
			hardware_update();
		}
#else
		hardware_run_cpu();
#endif
	}
//	t = timeGetTime() - t;
//	fprintf(stderr,"time=%d\n",t);
#ifdef EXPORT_DEBUG_TO_FILE
	if(fp_debug_log != NULL) {
		fclose(fp_debug_log);
		fp_debug_log = NULL;
	}
#endif
}

inline void hardware_run_cpu()
{
#if defined(USE_DEBUGGER) && defined(ENABLE_DEBUG_LOG)
	if(debug_trace && fp_debug_log != NULL) {
		char buffer[256];
		debugger_dasm(buffer, 256, CPU_GET_NEXT_PC(), CPU_EIP);
		fprintf(fp_debug_log, "%x:%x %s\n", CPU_CS, CPU_EIP, buffer);
	}
#endif
	CPU_EXECUTE();
	if(CPU_EIP_CHANGED) {
		idle_ops++;
	}
	if(msdos_stat & REQ_SYSCALL) {
		msdos_stat &= ~REQ_SYSCALL;
		msdos_syscall(msdos_int_num);
	}
	if(++update_ops >= UPDATE_OPS) {
		update_ops = 0;
		hardware_update();
	}
}

void hardware_update()
{
	static UINT32 prev_time = 0;
	UINT32 cur_time = timeGetTime();
	
	if(prev_time != cur_time) {
		// update pit and raise IRQ 0
#ifndef PIT_ALWAYS_RUNNING
		if(pit_active)
#endif
		{
			pit_run(0, cur_time);
//			pit_run(1, cur_time);
			pit_run(2, cur_time);
		}
		refresh_count = (int)(PIT_FREQ / 1000.0 / PIT_COUNT_VALUE(1) + 0.5);
		
		// update sio and raise IRQ 4/3
		for(int c = 0; c < 4; c++) {
			sio_update(c);
		}
		
		// update keyboard and mouse
		static UINT32 prev_tick = 0;
		UINT32 cur_tick = cur_time / 32;
		
		if(prev_tick != cur_tick) {
			// update keyboard flags
/*			UINT8 state;
			state  = KeyLocked (VK_INSERT  ) ? 0x80 : 0;
			state |= KeyLocked (VK_CAPITAL ) ? 0x40 : 0;
			state |= KeyLocked (VK_NUMLOCK ) ? 0x20 : 0;
			state |= KeyLocked (VK_SCROLL  ) ? 0x10 : 0;
			state |= KeyPressed(VK_MENU    ) ? 0x08 : 0;
			state |= KeyPressed(VK_CONTROL ) ? 0x04 : 0;
			state |= KeyPressed(VK_LSHIFT  ) ? 0x02 : 0;
			state |= KeyPressed(VK_RSHIFT  ) ? 0x01 : 0;
			mem[0x417] = state;
			state  = KeyPressed(VK_INSERT  ) ? 0x80 : 0;
			state |= KeyPressed(VK_CAPITAL ) ? 0x40 : 0;
			state |= KeyPressed(VK_NUMLOCK ) ? 0x20 : 0;
			state |= KeyPressed(VK_SCROLL  ) ? 0x10 : 0;
//			state |= KeyLocked (VK_PAUSE   ) ? 0x08 : 0;
//			state |= KeyPressed(VK_SYSREQ  ) ? 0x04 : 0;
			state |= KeyPressed(VK_LMENU   ) ? 0x02 : 0;
			state |= KeyPressed(VK_LCONTROL) ? 0x01 : 0;
			mem[0x418] = state;*/
			
			// update console input if needed
			if(!key_changed || mouse.hidden == 0) {
				update_console_input();
			}
			
			// raise IRQ 1 if key is pressed/released or key buffer is not empty
			if(!(kbd_status & 1)) {
				if(kbc_buffer != NULL) {
					enter_key_buf_lock();
					if(!kbc_buffer->empty()) {
						// the keyboard port was read without calling
						// bios int 9 handler so clear stale key code
						if(key_port_read && key_port_has_key) {
							kbc_buffer->read();
						}
					}
					if(!kbc_buffer->empty()) {
						// show top key data in keyboard controller buffer
						// it will be removed from buffer in IRQ 1 handler
						int key_data = kbc_buffer->read_not_remove(0);
						kbd_data = (UINT8)((key_data >> 16) & 0xff);
						key_port_has_key = true;
						key_port_read = false;
						kbd_status |= 1;
					} else if(!pcbios_is_key_buffer_empty()) {
						// we want to raise IRQ 1 to notify key buffer is not empty,
						// but we have no key data in keyboard controller buffer
						key_port_has_key = false;
						kbd_data = 0;
						kbd_status |= 1;
					}
					leave_key_buf_lock();
				}
			}
			if(kbd_status & 1) {
				pic_req(0, 1, 1);
			}
			key_changed = false;
			
			// raise IRQ 12 if mouse status is changed
			if((mouse.status & 0x1f) && mouse.call_addr_ps2.dw && mouse.enabled_ps2) {
				mouse.status_irq = 0; // ???
				mouse.status_irq_alt = 0; // ???
				mouse.status_irq_ps2 = mouse.status & 0x1f;
				mouse.status = 0;
				pic_req(1, 4, 1);
			} else if((mouse.status & mouse.call_mask) && mouse.call_addr.dw) {
				mouse.status_irq = mouse.status & mouse.call_mask;
				mouse.status_irq_alt = 0; // ???
				mouse.status_irq_ps2 = 0; // ???
				mouse.status &= ~mouse.call_mask;
				pic_req(1, 4, 1);
			} else {
				for(int i = 0; i < 8; i++) {
					if((mouse.status_alt & (1 << i)) && mouse.call_addr_alt[i].dw) {
						mouse.status_irq = 0; // ???
						mouse.status_irq_alt = 0;
						mouse.status_irq_ps2 = 0; // ???
						for(int j = 0; j < 8; j++) {
							if((mouse.status_alt & (1 << j)) && mouse.call_addr_alt[i].dw == mouse.call_addr_alt[j].dw) {
								mouse.status_irq_alt |=  (1 << j);
								mouse.status_alt     &= ~(1 << j);
							}
						}
						pic_req(1, 4, 1);
						break;
					}
				}
			}
			
			prev_tick = cur_tick;
		}
		
		// update cursor size/position by CRTC
		if(crtc_changed[10] != 0 || crtc_changed[11] != 0) {
			int size = (int)(crtc_regs[11] & 7) - (int)(crtc_regs[10] & 7) + 1;
			if(!((crtc_regs[10] & 0x20) != 0 || size < 0)) {
				ci_new.bVisible = TRUE;
				ci_new.dwSize = (size + 2) * 100 / (8 + 2);
			} else {
				ci_new.bVisible = FALSE;
			}
			crtc_changed[10] = crtc_changed[11] = 0;
		}
		if(crtc_changed[14] != 0 || crtc_changed[15] != 0) {
			if(cursor_moved) {
				pcbios_update_cursor_position();
				cursor_moved = false;
			}
			int position = crtc_regs[14] * 256 + crtc_regs[15];
			int width = *(UINT16 *)(mem + 0x44a);
			COORD co;
			co.X = position % width;
			co.Y = position / width + scr_top;
			MySetConsoleCursorPosition(hConOut, co);
			
			crtc_changed[14] = crtc_changed[15] = 0;
			cursor_moved_by_crtc = true;
		}
		
		// update cursor info
		if(!hide_cursor && !use_vt && !is_cursor_blink_off()) {
			ci_new.bVisible = TRUE;
		}
		if(!(ci_old.dwSize == ci_new.dwSize && ci_old.bVisible == ci_new.bVisible)) {
			if(use_vt) {
				const char *buf;
				if(!ci_new.bVisible) {
					buf = "\x1b[?25l";
				} else if(ci_new.dwSize < 50) {
					buf = "\x1b[?25h\x1b[3 q";
				} else {
					buf = "\x1b[?25h\x1b[1 q";
				}
				WriteConsoleA(hConOut, buf, strlen(buf), NULL, NULL);
			} else {
				SetConsoleCursorInfo(hConOut, &ci_new);
				restore_console_cursor = true;
			}
		}
		ci_old = ci_new;
		
		// update daily timer counter
		pcbios_update_daily_timer_counter();
		
		prev_time = cur_time;
	}
}

// EMS

void ems_init()
{
	memset(ems_handles, 0, sizeof(ems_handles));
	memset(ems_pages, 0, sizeof(ems_pages));
	free_ems_pages = MAX_EMS_PAGES;
}

void ems_finish()
{
	ems_release();
}

void ems_release()
{
	for(int i = 1; i <= MAX_EMS_HANDLES; i++) {
		if(ems_handles[i].buffer != NULL) {
			free(ems_handles[i].buffer);
			ems_handles[i].buffer = NULL;
		}
	}
}

void ems_allocate_pages(int handle, int pages)
{
	if(pages > 0) {
		ems_handles[handle].buffer = (UINT8 *)calloc(1, 0x4000 * pages);
	} else {
		ems_handles[handle].buffer = NULL;
	}
	ems_handles[handle].pages = pages;
	ems_handles[handle].allocated = true;
	free_ems_pages -= pages;
}

void ems_reallocate_pages(int handle, int pages)
{
	if(ems_handles[handle].allocated) {
		if(ems_handles[handle].pages != pages) {
			UINT8 *new_buffer = NULL;
			
			if(pages > 0) {
				new_buffer = (UINT8 *)calloc(1, 0x4000 * pages);
			}
			if(ems_handles[handle].buffer != NULL) {
				if(new_buffer != NULL) {
					if(pages > ems_handles[handle].pages) {
						memcpy(new_buffer, ems_handles[handle].buffer, 0x4000 * ems_handles[handle].pages);
					} else {
						memcpy(new_buffer, ems_handles[handle].buffer, 0x4000 * pages);
					}
				}
				free(ems_handles[handle].buffer);
				ems_handles[handle].buffer = NULL;
			}
			free_ems_pages += ems_handles[handle].pages;
			
			ems_handles[handle].buffer = new_buffer;
			ems_handles[handle].pages = pages;
			free_ems_pages -= pages;
		}
	} else {
		ems_allocate_pages(handle, pages);
	}
}

void ems_release_pages(int handle)
{
	if(ems_handles[handle].allocated) {
		if(ems_handles[handle].buffer != NULL) {
			free(ems_handles[handle].buffer);
			ems_handles[handle].buffer = NULL;
		}
		free_ems_pages += ems_handles[handle].pages;
		ems_handles[handle].allocated = false;
	}
}

void ems_map_page(int physical, int handle, int logical)
{
	if(ems_pages[physical].mapped) {
		if(ems_pages[physical].handle == handle && ems_pages[physical].page == logical) {
			return;
		}
		ems_unmap_page(physical);
	}
	if(ems_handles[handle].allocated && ems_handles[handle].buffer != NULL && logical < ems_handles[handle].pages) {
		memcpy(mem + EMS_TOP + 0x4000 * physical, ems_handles[handle].buffer + 0x4000 * logical, 0x4000);
	}
	ems_pages[physical].handle = handle;
	ems_pages[physical].page = logical;
	ems_pages[physical].mapped = true;
}

void ems_unmap_page(int physical)
{
	if(ems_pages[physical].mapped) {
		int handle = ems_pages[physical].handle;
		int logical = ems_pages[physical].page;
		
		if(ems_handles[handle].allocated && ems_handles[handle].buffer != NULL && logical < ems_handles[handle].pages) {
			memcpy(ems_handles[handle].buffer + 0x4000 * logical, mem + EMS_TOP + 0x4000 * physical, 0x4000);
		}
		ems_pages[physical].mapped = false;
	}
}

// DMA

void dma_init()
{
	memset(dma, 0, sizeof(dma));
	for(int c = 0; c < 2; c++) {
//		for(int ch = 0; ch < 4; ch++) {
//			dma[c].ch[ch].creg.w = dma[c].ch[ch].bcreg.w = 0xffff;
//		}
		dma_reset(c);
	}
}

void dma_reset(int c)
{
	dma[c].low_high = false;
	dma[c].cmd = dma[c].req = dma[c].tc = 0;
	dma[c].mask = 0xff;
}

void dma_write(int c, UINT32 addr, UINT8 data)
{
	int ch = (addr >> 1) & 3;
	UINT8 bit = 1 << (data & 3);
	
	switch(addr & 0x0f) {
	case 0x00: case 0x02: case 0x04: case 0x06:
		if(dma[c].low_high) {
			dma[c].ch[ch].bareg.b.h = data;
		} else {
			dma[c].ch[ch].bareg.b.l = data;
		}
		dma[c].ch[ch].areg.w = dma[c].ch[ch].bareg.w;
		dma[c].low_high = !dma[c].low_high;
		break;
	case 0x01: case 0x03: case 0x05: case 0x07:
		if(dma[c].low_high) {
			dma[c].ch[ch].bcreg.b.h = data;
		} else {
			dma[c].ch[ch].bcreg.b.l = data;
		}
		dma[c].ch[ch].creg.w = dma[c].ch[ch].bcreg.w;
		dma[c].low_high = !dma[c].low_high;
		break;
	case 0x08:
		// command register
		dma[c].cmd = data;
		break;
	case 0x09:
		// dma[c].request register
		if(data & 4) {
			if(!(dma[c].req & bit)) {
				dma[c].req |= bit;
//				dma_run(c, ch);
			}
		} else {
			dma[c].req &= ~bit;
		}
		break;
	case 0x0a:
		// single mask register
		if(data & 4) {
			dma[c].mask |= bit;
		} else {
			dma[c].mask &= ~bit;
		}
		break;
	case 0x0b:
		// mode register
		dma[c].ch[data & 3].mode = data;
		break;
	case 0x0c:
		dma[c].low_high = false;
		break;
	case 0x0d:
		// clear master
		dma_reset(c);
		break;
	case 0x0e:
		// clear mask register
		dma[c].mask = 0;
		break;
	case 0x0f:
		// all mask register
		dma[c].mask = data & 0x0f;
		break;
	}
}

UINT8 dma_read(int c, UINT32 addr)
{
	int ch = (addr >> 1) & 3;
	UINT8 val = 0xff;
	
	switch(addr & 0x0f) {
	case 0x00: case 0x02: case 0x04: case 0x06:
		if(dma[c].low_high) {
			val = dma[c].ch[ch].areg.b.h;
		} else {
			val = dma[c].ch[ch].areg.b.l;
		}
		dma[c].low_high = !dma[c].low_high;
		return(val);
	case 0x01: case 0x03: case 0x05: case 0x07:
		if(dma[c].low_high) {
			val = dma[c].ch[ch].creg.b.h;
		} else {
			val = dma[c].ch[ch].creg.b.l;
		}
		dma[c].low_high = !dma[c].low_high;
		return(val);
	case 0x08:
		// status register
		val = (dma[c].req << 4) | dma[c].tc;
		dma[c].tc = 0;
		return(val);
	case 0x0d:
		// temporary register (intel 82374 does not support)
		return(dma[c].tmp & 0xff);
	case 0x0f:
		// mask register (intel 82374 does support)
		return(dma[c].mask);
	}
	return(0xff);
}

void dma_page_write(int c, int ch, UINT8 data)
{
	dma[c].ch[ch].pagereg = data;
}

UINT8 dma_page_read(int c, int ch)
{
	return(dma[c].ch[ch].pagereg);
}

void dma_req(int c, int ch, bool req)
{
	UINT8 bit = 1 << ch;
	
	if(req) {
		if(!(dma[c].req & bit)) {
			dma[c].req |= bit;
			dma_run(c, ch);
		}
	} else {
		dma[c].req &= ~bit;
	}
}

void dma_run(int c, int ch)
{
	UINT8 bit = 1 << ch;
	
	if((dma[c].req & bit) && !(dma[c].mask & bit)) {
		// execute dma
		while(dma[c].req & bit) {
			if(ch == 0 && (dma[c].cmd & 0x01)) {
				// memory -> memory
				UINT32 saddr = dma[c].ch[0].areg.w | (dma[c].ch[0].pagereg << 16);
				UINT32 daddr = dma[c].ch[1].areg.w | (dma[c].ch[1].pagereg << 16);
				
				if(c == 0) {
					dma[c].tmp = read_byte(saddr);
					write_byte(daddr, dma[c].tmp);
				} else {
					dma[c].tmp = read_word(saddr << 1);
					write_word(daddr << 1, dma[c].tmp);
				}
				if(!(dma[c].cmd & 0x02)) {
					if(dma[c].ch[0].mode & 0x20) {
						dma[c].ch[0].areg.w--;
						if(dma[c].ch[0].areg.w == 0xffff) {
							dma[c].ch[0].pagereg--;
						}
					} else {
						dma[c].ch[0].areg.w++;
						if(dma[c].ch[0].areg.w == 0) {
							dma[c].ch[0].pagereg++;
						}
					}
				}
				if(dma[c].ch[1].mode & 0x20) {
					dma[c].ch[1].areg.w--;
					if(dma[c].ch[1].areg.w == 0xffff) {
						dma[c].ch[1].pagereg--;
					}
				} else {
					dma[c].ch[1].areg.w++;
					if(dma[c].ch[1].areg.w == 0) {
						dma[c].ch[1].pagereg++;
					}
				}
				
				// check dma condition
				if(dma[c].ch[0].creg.w-- == 0) {
					if(dma[c].ch[0].mode & 0x10) {
						// self initialize
						dma[c].ch[0].areg.w = dma[c].ch[0].bareg.w;
						dma[c].ch[0].creg.w = dma[c].ch[0].bcreg.w;
					} else {
//						dma[c].mask |= bit;
					}
				}
				if(dma[c].ch[1].creg.w-- == 0) {
					// terminal count
					if(dma[c].ch[1].mode & 0x10) {
						// self initialize
						dma[c].ch[1].areg.w = dma[c].ch[1].bareg.w;
						dma[c].ch[1].creg.w = dma[c].ch[1].bcreg.w;
					} else {
						dma[c].mask |= bit;
					}
					dma[c].req &= ~bit;
					dma[c].tc |= bit;
				}
			} else {
				UINT32 addr = dma[c].ch[ch].areg.w | (dma[c].ch[ch].pagereg << 16);
				
				if((dma[c].ch[ch].mode & 0x0c) == 0x00) {
					// verify
				} else if((dma[c].ch[ch].mode & 0x0c) == 0x04) {
					// io -> memory
					if(c == 0) {
						dma[c].tmp = read_io_byte(dma[c].ch[ch].port);
						write_byte(addr, dma[c].tmp);
					} else {
						dma[c].tmp = read_io_word(dma[c].ch[ch].port);
						write_word(addr << 1, dma[c].tmp);
					}
				} else if((dma[c].ch[ch].mode & 0x0c) == 0x08) {
					// memory -> io
					if(c == 0) {
						dma[c].tmp = read_byte(addr);
						write_io_byte(dma[c].ch[ch].port, dma[c].tmp);
					} else {
						dma[c].tmp = read_word(addr << 1);
						write_io_word(dma[c].ch[ch].port, dma[c].tmp);
					}
				}
				if(dma[c].ch[ch].mode & 0x20) {
					dma[c].ch[ch].areg.w--;
					if(dma[c].ch[ch].areg.w == 0xffff) {
						dma[c].ch[ch].pagereg--;
					}
				} else {
					dma[c].ch[ch].areg.w++;
					if(dma[c].ch[ch].areg.w == 0) {
						dma[c].ch[ch].pagereg++;
					}
				}
				
				// check dma condition
				if(dma[c].ch[ch].creg.w-- == 0) {
					// terminal count
					if(dma[c].ch[ch].mode & 0x10) {
						// self initialize
						dma[c].ch[ch].areg.w = dma[c].ch[ch].bareg.w;
						dma[c].ch[ch].creg.w = dma[c].ch[ch].bcreg.w;
					} else {
						dma[c].mask |= bit;
					}
					dma[c].req &= ~bit;
					dma[c].tc |= bit;
				} else if((dma[c].ch[ch].mode & 0xc0) == 0x40) {
					// single mode
					break;
				}
			}
		}
	}
}

void dma_run()
{
	for(int c = 0; c < 2; c++) {
		for(int ch = 0; ch < 4; ch++) {
			dma_run(c, ch);
		}
	}
}

// PIC

void pic_init()
{
	memset(pic, 0, sizeof(pic));
	
	// from Bochs BIOS
	pic_write(0, 0, 0x11);	// ICW1 = 11h
	pic_write(0, 1, 0x08);	// ICW2 = 08h
	pic_write(0, 1, 0x04);	// ICW3 = 04h
	pic_write(0, 1, 0x01);	// ICW4 = 01h
	pic_write(0, 1, 0xb8);	// OCW1 = B8h
	pic_write(1, 0, 0x11);	// ICW1 = 11h
	pic_write(1, 1, 0x70);	// ICW2 = 70h
	pic_write(1, 1, 0x02);	// ICW3 = 02h
	pic_write(1, 1, 0x01);	// ICW4 = 01h
	pic_write(1, 1, 0xff);	// OCW1 = FFh
}

void pic_write(int c, UINT32 addr, UINT8 data)
{
	if(addr & 1) {
		if(pic[c].icw2_r) {
			// ICW2
			pic[c].icw2 = data;
			pic[c].icw2_r = 0;
		} else if(pic[c].icw3_r) {
			// ICW3
			pic[c].icw3 = data;
			pic[c].icw3_r = 0;
		} else if(pic[c].icw4_r) {
			// ICW4
			pic[c].icw4 = data;
			pic[c].icw4_r = 0;
		} else {
			// OCW1
			pic[c].imr = data;
		}
	} else {
		if(data & 0x10) {
			// ICW1
			pic[c].icw1 = data;
			pic[c].icw2_r = 1;
			pic[c].icw3_r = (data & 2) ? 0 : 1;
			pic[c].icw4_r = data & 1;
			pic[c].irr = 0;
			pic[c].isr = 0;
			pic[c].imr = 0;
			pic[c].prio = 0;
			if(!(pic[c].icw1 & 1)) {
				pic[c].icw4 = 0;
			}
			pic[c].ocw3 = 0;
		} else if(data & 8) {
			// OCW3
			if(!(data & 2)) {
				data = (data & ~1) | (pic[c].ocw3 & 1);
			}
			if(!(data & 0x40)) {
				data = (data & ~0x20) | (pic[c].ocw3 & 0x20);
			}
			pic[c].ocw3 = data;
		} else {
			// OCW2
			int level = 0;
			if(data & 0x40) {
				level = data & 7;
			} else {
				if(!pic[c].isr) {
					return;
				}
				level = pic[c].prio;
				while(!(pic[c].isr & (1 << level))) {
					level = (level + 1) & 7;
				}
			}
			if(data & 0x80) {
				pic[c].prio = (level + 1) & 7;
			}
			if(data & 0x20) {
				pic[c].isr &= ~(1 << level);
			}
		}
	}
	pic_update();
}

UINT8 pic_read(int c, UINT32 addr)
{
	if(addr & 1) {
		return(pic[c].imr);
	} else {
		// polling mode is not supported...
		//if(pic[c].ocw3 & 4) {
		//	return ???;
		//}
		if(pic[c].ocw3 & 1) {
			return(pic[c].isr);
		} else {
			return(pic[c].irr);
		}
	}
}

void pic_req(int c, int level, int signal)
{
	if(signal) {
		pic[c].irr |= (1 << level);
	} else {
		pic[c].irr &= ~(1 << level);
	}
	pic_update();
}

int pic_ack()
{
	// ack (INTA=L)
	pic[pic_req_chip].isr |= pic_req_bit;
	pic[pic_req_chip].irr &= ~pic_req_bit;
	if(pic_req_chip > 0) {
		// update isr and irr of master
		UINT8 slave = 1 << (pic[pic_req_chip].icw3 & 7);
		pic[pic_req_chip - 1].isr |= slave;
		pic[pic_req_chip - 1].irr &= ~slave;
	}
	//if(pic[pic_req_chip].icw4 & 1) {
		// 8086 mode
		int vector = (pic[pic_req_chip].icw2 & 0xf8) | pic_req_level;
	//} else {
	//	// 8080 mode
	//	UINT16 addr = (UINT16)pic[pic_req_chip].icw2 << 8;
	//	if(pic[pic_req_chip].icw1 & 4) {
	//		addr |= (pic[pic_req_chip].icw1 & 0xe0) | (pic_req_level << 2);
	//	} else {
	//		addr |= (pic[pic_req_chip].icw1 & 0xc0) | (pic_req_level << 3);
	//	}
	//	vector = 0xcd | (addr << 8);
	//}
	if(pic[pic_req_chip].icw4 & 2) {
		// auto eoi
		pic[pic_req_chip].isr &= ~pic_req_bit;
	}
	return(vector);
}

void pic_update()
{
	for(int c = 0; c < 2; c++) {
		UINT8 irr = pic[c].irr;
		if(c + 1 < 2) {
			// this is master
			if(pic[c + 1].irr & (~pic[c + 1].imr)) {
				// request from slave
				irr |= 1 << (pic[c + 1].icw3 & 7);
			}
		}
		irr &= (~pic[c].imr);
		if(!irr) {
			break;
		}
		if(!(pic[c].ocw3 & 0x20)) {
			irr |= pic[c].isr;
		}
		int level = pic[c].prio;
		UINT8 bit = 1 << level;
		while(!(irr & bit)) {
			level = (level + 1) & 7;
			bit = 1 << level;
		}
		if((c + 1 < 2) && (pic[c].icw3 & bit)) {
			// check slave
			continue;
		}
		if(pic[c].isr & bit) {
			break;
		}
		// interrupt request
		pic_req_chip = c;
		pic_req_level = level;
		pic_req_bit = bit;
		CPU_IRQ_LINE(TRUE);
		return;
	}
	CPU_IRQ_LINE(FALSE);
}

// PIO

void pio_init()
{
//	bool conv_mode = (get_input_code_page() == 932);
	
	memset(pio, 0, sizeof(pio));
	
	for(int c = 0; c < 3; c++) {
		pio[c].stat = 0xdf;
		pio[c].ctrl = 0x0c;
		pio[c].conv_mode = enable_sjis2jis;
	}
}

void pio_finish()
{
	pio_release();
}

void pio_release()
{
	for(int c = 0; c < 3; c++) {
		if(pio[c].fp != NULL) {
			if(pio[c].jis_mode) {
				fputc(0x1c, pio[c].fp);
				fputc(0x2e, pio[c].fp);
			}
			fclose(pio[c].fp);
			pio[c].fp = NULL;
		}
	}
#ifdef SUPPORT_NP21W_PRINTER
	if(printer != NULL) {
		printer->release(printer);
		printer = NULL;
	}
#endif
}

void pio_write(int c, UINT32 addr, UINT8 data)
{
	switch(addr & 3) {
	case 0:
		pio[c].data = data;
		break;
	case 2:
		if((pio[c].ctrl & 0x01) && !(data & 0x01)) {
			// strobe H -> L
			if(pio[c].data == 0x0d && (data & 0x02)) {
				// auto feed
				printer_out(c, 0x0d);
				printer_out(c, 0x0a);
			} else {
				printer_out(c, pio[c].data);
			}
			pio[c].stat &= ~0x40; // set ack
		}
		pio[c].ctrl = data;
		break;
	}
}

UINT8 pio_read(int c, UINT32 addr)
{
	switch(addr & 3) {
	case 0:
		if(pio[c].ctrl & 0x20) {
			// input mode
			return(0xff);
		}
		return(pio[c].data);
	case 1:
		{
			UINT8 stat = pio[c].stat;
			pio[c].stat |= 0x40; // clear ack
			return(stat);
		}
	case 2:
		return(pio[c].ctrl);
	}
	return(0xff);
}

void printer_out(int c, UINT8 data)
{
	SYSTEMTIME time = {0};
	bool jis_mode = false;
	
	GetLocalTime(&time);
	
	if(pio[c].fp != NULL) {
		// if at least 1000ms passed from last written, close the current file
		FILETIME ftime1 = {0};
		FILETIME ftime2 = {0};
		SystemTimeToFileTime(&pio[c].time, &ftime1);
		SystemTimeToFileTime(&time, &ftime2);
		ULARGE_INTEGER u1, u2;
		u1.LowPart  = ftime1.dwLowDateTime;
		u1.HighPart = ftime1.dwHighDateTime;
		u2.LowPart  = ftime2.dwLowDateTime;
		u2.HighPart = ftime2.dwHighDateTime;
		INT64 msec = (u2.QuadPart - u1.QuadPart) / 10000;
		
		if(msec >= 1000) {
			if(pio[c].jis_mode) {
				fputc(0x1c, pio[c].fp);
				fputc(0x2e, pio[c].fp);
				jis_mode = true;
			}
			fclose(pio[c].fp);
			pio[c].fp = NULL;
		}
	}
	if(pio[c].fp == NULL) {
		// create a new file in the temp folder
		char file_name[MAX_PATH];
		
		my_snprintf(file_name, sizeof(file_name), "%u-%0.2u-%0.2u_%0.2u-%0.2u-%0.2u.PRN", time.wYear, time.wMonth, time.wDay, time.wHour, time.wMinute, time.wSecond);
		if(GetTempPathA(MAX_PATH, pio[c].path)) {
			my_strcat_s(pio[c].path, sizeof(pio[c].path), file_name);
		} else {
			my_strcpy_s(pio[c].path, sizeof(pio[c].path), file_name);
		}
		pio[c].fp = fopen(pio[c].path, "w+b");
	}
	if(pio[c].fp != NULL) {
		if(jis_mode) {
			fputc(0x1c, pio[c].fp);
			fputc(0x26, pio[c].fp);
		}
		fputc(data, pio[c].fp);
		
		// reopen file if 1ch 26h 1ch 2eh (kanji-on  kanji-off) are written at the top
		if(data == 0x2e && ftell(pio[c].fp) == 4) {
			UINT8 buffer[4];
			fseek(pio[c].fp, 0, SEEK_SET);
			fread(buffer, 4, 1, pio[c].fp);
			if(buffer[0] == 0x1c && buffer[1] == 0x26 && buffer[2] == 0x1c/* && buffer[3] == 0x2e*/) {
				fclose(pio[c].fp);
				pio[c].fp = fopen(pio[c].path, "w+b");
			}
		}
		pio[c].time = time;
	}
#ifdef SUPPORT_NP21W_PRINTER
	if(c == 0 && printer_type != PRINTER_NONE) {
		if(printer == NULL) {
			COMCFG comcfg = {
				0, 0, 0x3e, 19200,
				OEMTEXT(""), OEMTEXT(""), OEMTEXT(""), OEMTEXT(""), 0, 1, OEMTEXT(""), 1000,
#if defined(SUPPORT_NAMED_PIPE)
				OEMTEXT("NamedPipeLPT"), OEMTEXT("."),
#endif
				OEMTEXT(""), 1000, 1, 130, 1, 0, 0, 0, 100
			};
			if(printer_type == PRINTER_ESCP) {
				comcfg.spoolEmulation = PRINT_EMU_MODE_ESCP;
				printer = CComSpooler::CreateInstance(&comcfg);
#ifdef SUPPORT_PRINT_PR201
			} else if(printer_type == PRINTER_PCPR201) {
				comcfg.spoolEmulation = PRINT_EMU_MODE_PR201;
				printer = CComSpooler::CreateInstance(&comcfg);
#endif
			} else if(printer_type == PRINTER_LPT1) {
				printer = CComPara::CreateInstance(1);
			} else if(printer_type == PRINTER_FILE) {
				if(GetTempPath(array_length(comcfg.dirpath), comcfg.dirpath)) {
					printer = CComFile::CreateInstance(comcfg.dirpath, comcfg.fileTimeout);
				}
#if defined(SUPPORT_NAMED_PIPE)
			} else if(printer_type == PRINTER_PIPE) {
				if(pipename[0] != _T('\0')) {
					_tcscpy_s(comcfg.pipename, array_length(comcfg.pipename), pipename);
				}
				if(pipeserv[0] != _T('\0')) {
					_tcscpy_s(comcfg.pipeserv, array_length(comcfg.pipeserv), pipeserv);
				}
				printer = CComPipe::CreateInstance(comcfg.pipename, comcfg.pipeserv);
#endif
			}
		}
		if(printer != NULL) {
			printer->write(printer, (UINT8)data);
		}
	}
#endif
}

#ifdef SUPPORT_NP21W_PRINTER
DWORD GetTickCounter()
{
	return timeGetTime();
}

BOOL MyGetDefaultPrinter(LPTSTR pszBuffer, LPDWORD pcchBuffer)
{
	BOOL bResult = FALSE;
	if(is_win2k_or_later) {
		HMODULE hLibrary = NULL;
		typedef BOOL (WINAPI* GetDefaultPrinterFunction)(LPTSTR, LPDWORD);
		GetDefaultPrinterFunction lpfnGetDefaultPrinter = NULL;
		
		if((hLibrary = LoadLibrary(_T("winspool.drv"))) != NULL) {
#ifdef _UNICODE
			if((lpfnGetDefaultPrinter = reinterpret_cast<GetDefaultPrinterFunction>(::GetProcAddress(hLibrary, "GetDefaultPrinterW"))) != NULL)
#else
			if((lpfnGetDefaultPrinter = reinterpret_cast<GetDefaultPrinterFunction>(::GetProcAddress(hLibrary, "GetDefaultPrinterA"))) != NULL)
#endif
			{
				bResult = lpfnGetDefaultPrinter(pszBuffer, pcchBuffer);
			}
			FreeLibrary(hLibrary);
		}
	} else {
		TCHAR szDevices[1024];
		DWORD dwLen = GetProfileString(_T("windows"), _T("device"), _T(""), szDevices, array_length(szDevices));
		if(dwLen == 0) {
			SetLastError(ERROR_FILE_NOT_FOUND);
		} else {
			LPTSTR pComma = _tcschr((_TXCHAR *)szDevices, _T(','));
			if(pComma != NULL) {
				*pComma = _T('\0');
			}
			DWORD dwRequired = (DWORD)_tcslen(szDevices) + 1;
			if(pszBuffer == NULL || *pcchBuffer < dwRequired) {
				*pcchBuffer = dwRequired;
				SetLastError(ERROR_INSUFFICIENT_BUFFER);
			} else {
				_tcsncpy(pszBuffer, szDevices, *pcchBuffer);
				pszBuffer[*pcchBuffer - 1] = _T('\0');
				*pcchBuffer = dwRequired;
				bResult = TRUE;
			}
		}
	}
	return bResult;
}
#endif

// PIT

void pit_init()
{
	memset(pit, 0, sizeof(pit));
	for(int ch = 0; ch < 3; ch++) {
		pit[ch].count_reg = 0;
		pit[ch].ctrl_reg = 0x36;
		pit[ch].mode = 3;
		pit[ch].count = 0x10000;
	}
	
	pit_write(3, 0x36); // mode 3
	pit_write(0, 0x00); // count = 65536 (18.2Hz)
	pit_write(0, 0x00);
#if 0
//	pit_write(3, 0x74); // mode 2
//	pit_write(1, 0x12); // count = 18 (15us)
//	pit_write(1, 0x00);
#else
	pit[1].count_reg = 18;
	pit[1].ctrl_reg = 0x34;
	pit[1].mode = 2;
	pit[1].count = PIT_COUNT_VALUE(1);
#endif
	pit_write(3, 0xb6); // mode 3
	pit_write(2, 0x28); // count = 1320 (904Hz)
	pit_write(2, 0x05);
}

void pit_write(int ch, UINT8 val)
{
#ifndef PIT_ALWAYS_RUNNING
	if(!pit_active) {
		pit_active = 1;
		pit_init();
	}
#endif
	switch(ch) {
	case 0:
	case 1:
	case 2:
		// write count register
		if(!pit[ch].low_write && !pit[ch].high_write) {
			if(pit[ch].ctrl_reg & 0x10) {
				pit[ch].low_write = 1;
			}
			if(pit[ch].ctrl_reg & 0x20) {
				pit[ch].high_write = 1;
			}
		}
		if(pit[ch].low_write) {
			pit[ch].count_reg = val;
			pit[ch].low_write = 0;
		} else if(pit[ch].high_write) {
			if((pit[ch].ctrl_reg & 0x30) == 0x20) {
				pit[ch].count_reg = val << 8;
			} else {
				pit[ch].count_reg |= val << 8;
			}
			pit[ch].high_write = 0;
		}
		// start count
		if(!pit[ch].low_write && !pit[ch].high_write) {
			if(pit[ch].mode == 0 || pit[ch].mode == 4 || pit[ch].prev_time == 0) {
				pit[ch].count = PIT_COUNT_VALUE(ch);
				pit[ch].prev_time = timeGetTime();
				pit[ch].expired_time = pit[ch].prev_time + pit_get_expired_time(ch);
			}
		}
		break;
	case 3: // ctrl reg
		if((val & 0xc0) == 0xc0) {
			// i8254 read-back command
			for(ch = 0; ch < 3; ch++) {
				if(!(val & 0x10) && !pit[ch].status_latched) {
					pit[ch].status = pit[ch].ctrl_reg & 0x3f;
					pit[ch].status_latched = 1;
				}
				if(!(val & 0x20) && !pit[ch].count_latched) {
					pit_latch_count(ch);
				}
			}
		} else if((ch = (val >> 6) & 3) < 3) { // NOTE: this is always true, only for avoiding warnings of code analysis
			if(val & 0x30) {
				static const int modes[8] = {0, 1, 2, 3, 4, 5, 2, 3};
				pit[ch].mode = modes[(val >> 1) & 7];
				pit[ch].count_latched = 0;
				pit[ch].low_read = pit[ch].high_read = 0;
				pit[ch].low_write = pit[ch].high_write = 0;
				pit[ch].ctrl_reg = val;
				// stop count
				pit[ch].prev_time = pit[ch].expired_time = 0;
				pit[ch].count_reg = 0;
			} else if(!pit[ch].count_latched) {
				pit_latch_count(ch);
			}
		}
		break;
	}
}

UINT8 pit_read(int ch)
{
#ifndef PIT_ALWAYS_RUNNING
	if(!pit_active) {
		pit_active = 1;
		pit_init();
	}
#endif
	switch(ch) {
	case 0:
	case 1:
	case 2:
		if(pit[ch].status_latched) {
			pit[ch].status_latched = 0;
			return(pit[ch].status);
		}
		// if not latched, through current count
		if(!pit[ch].count_latched) {
			if(!pit[ch].low_read && !pit[ch].high_read) {
				pit_latch_count(ch);
			}
		}
		// return latched count
		if(pit[ch].low_read) {
			pit[ch].low_read = 0;
			if(!pit[ch].high_read) {
				pit[ch].count_latched = 0;
			}
			return(pit[ch].latch & 0xff);
		} else if(pit[ch].high_read) {
			pit[ch].high_read = 0;
			pit[ch].count_latched = 0;
			return((pit[ch].latch >> 8) & 0xff);
		}
	}
	return(0xff);
}

int pit_run(int ch, UINT32 cur_time)
{
	if(pit[ch].expired_time != 0 && cur_time >= pit[ch].expired_time) {
		pit[ch].count = PIT_COUNT_VALUE(ch);
		pit[ch].prev_time = pit[ch].expired_time;
		pit[ch].expired_time = pit[ch].prev_time + pit_get_expired_time(ch);
		if(cur_time >= pit[ch].expired_time) {
			pit[ch].prev_time = cur_time;
			pit[ch].expired_time = pit[ch].prev_time + pit_get_expired_time(ch);
		}
		if(ch == 0) {
			pic_req(0, 0, 1);
		} else if(ch == 2) {
			system_port |= 0x20;
		}
		return(1);
	}
	return(0);
}

void pit_latch_count(int ch)
{
	if(pit[ch].expired_time != 0) {
		UINT32 cur_time = timeGetTime();
		pit_run(ch, cur_time);
		UINT32 tmp = (pit[ch].count * (pit[ch].expired_time - cur_time)) / (pit[ch].expired_time - pit[ch].prev_time);
		UINT16 latch = (tmp != 0) ? (UINT16)tmp : 1;
		
		if(pit[ch].prev_latch == latch && pit[ch].expired_time > cur_time) {
			// decrement counter in 1msec period
			if(pit[ch].next_latch == 0) {
				tmp = (pit[ch].count * (pit[ch].expired_time - cur_time - 1)) / (pit[ch].expired_time - pit[ch].prev_time);
				pit[ch].next_latch = (tmp != 0) ? (UINT16)tmp : 1;
			}
			if(pit[ch].latch > pit[ch].next_latch) {
				pit[ch].latch--;
			}
		} else {
			pit[ch].prev_latch = pit[ch].latch = latch;
			pit[ch].next_latch = 0;
		}
	} else {
		pit[ch].latch = (UINT16)pit[ch].count;
		pit[ch].prev_latch = pit[ch].next_latch = 0;
	}
	pit[ch].count_latched = 1;
	if((pit[ch].ctrl_reg & 0x30) == 0x10) {
		// lower byte
		pit[ch].low_read = 1;
		pit[ch].high_read = 0;
	} else if((pit[ch].ctrl_reg & 0x30) == 0x20) {
		// upper byte
		pit[ch].low_read = 0;
		pit[ch].high_read = 1;
	} else {
		// lower -> upper
		pit[ch].low_read = pit[ch].high_read = 1;
	}
}

int pit_get_expired_time(int ch)
{
	pit[ch].accum += (UINT64)1024 * (UINT64)1000 * (UINT64)pit[ch].count / PIT_FREQ;
	UINT64 val = pit[ch].accum >> 10;
	pit[ch].accum -= val << 10;
	return((val != 0) ? val : 1);
}

// SIO

void sio_init()
{
	memset(sio, 0, sizeof(sio));
	memset(sio_mt, 0, sizeof(sio_mt));
	
	for(int c = 0; c < 4; c++) {
#ifdef SUPPORT_FOSSIL
		sio[c].send_buffer = new FIFO(SIO_BUFFER_SIZE);
#else
		sio[c].send_buffer = new FIFO(16);
#endif
		sio[c].recv_buffer = new FIFO(SIO_BUFFER_SIZE);
		
		sio[c].divisor.w = 12;		// 115200Hz / 9600Baud
		sio[c].line_ctrl = 0x03;	// 8bit, stop 1bit, non parity
		sio[c].modem_ctrl = 0x03;	// RTS = on, DTR = on
		sio[c].set_rts = sio[c].prev_set_rts = true;
		sio[c].set_dtr = sio[c].prev_set_dtr = true;
		sio[c].modem_stat = 0x30;	// CTS = on, DSR = on
		sio[c].prev_modem_stat = 0x30;
		sio[c].line_stat_buf = 0x60;	// send/recv buffers are empty
		sio[c].irq_identify = 0x01;	// no pending IRQ
#ifdef SUPPORT_UART
		sio[c].fifo_enabled = false;
		sio[c].rx_trigger_level = 1;
#endif
		
		InitializeCriticalSection(&sio_mt[c].csSendData);
		InitializeCriticalSection(&sio_mt[c].csRecvData);
		InitializeCriticalSection(&sio_mt[c].csLineCtrl);
		InitializeCriticalSection(&sio_mt[c].csLineStat);
		InitializeCriticalSection(&sio_mt[c].csSetBreak);
		InitializeCriticalSection(&sio_mt[c].csModemCtrl);
		InitializeCriticalSection(&sio_mt[c].csModemStat);
		
		if(sio_port_number[c] != 0) {
			sio[c].channel = c;
			sio_mt[c].hThread = CreateThread(NULL, 0, sio_thread, &sio[c], 0, NULL);
		}
	}
}

void sio_finish()
{
	for(int c = 0; c < 4; c++) {
		if(sio_mt[c].hThread != NULL) {
			WaitForSingleObject(sio_mt[c].hThread, INFINITE);
			CloseHandle(sio_mt[c].hThread);
			sio_mt[c].hThread = NULL;
		}
		DeleteCriticalSection(&sio_mt[c].csSendData);
		DeleteCriticalSection(&sio_mt[c].csRecvData);
		DeleteCriticalSection(&sio_mt[c].csLineCtrl);
		DeleteCriticalSection(&sio_mt[c].csLineStat);
		DeleteCriticalSection(&sio_mt[c].csSetBreak);
		DeleteCriticalSection(&sio_mt[c].csModemCtrl);
		DeleteCriticalSection(&sio_mt[c].csModemStat);
	}
	sio_release();
}

void sio_release()
{
	for(int c = 0; c < 4; c++) {
		// sio_thread() may access the resources :-(
		bool running = (sio_mt[c].hThread != NULL);
		
		if(running) {
			EnterCriticalSection(&sio_mt[c].csSendData);
		}
		if(sio[c].send_buffer != NULL) {
			delete sio[c].send_buffer;
			sio[c].send_buffer = NULL;
		}
		if(running) {
			LeaveCriticalSection(&sio_mt[c].csSendData);
			EnterCriticalSection(&sio_mt[c].csRecvData);
		}
		if(sio[c].recv_buffer != NULL) {
			delete sio[c].recv_buffer;
			sio[c].recv_buffer = NULL;
		}
		if(running) {
			LeaveCriticalSection(&sio_mt[c].csRecvData);
		}
	}
}

void sio_write(int c, UINT32 addr, UINT8 data)
{
	switch(addr & 7) {
	case 0:
		if(sio[c].selector & 0x80) {
			if(sio[c].divisor.b.l != data) {
				EnterCriticalSection(&sio_mt[c].csLineCtrl);
				sio[c].divisor.b.l = data;
				LeaveCriticalSection(&sio_mt[c].csLineCtrl);
			}
		} else {
			EnterCriticalSection(&sio_mt[c].csSendData);
			if(sio[c].send_buffer != NULL) {
				sio[c].send_buffer->write(data);
			}
			// transmitter holding/shift registers are not empty
			sio[c].line_stat_buf &= ~0x60;
			LeaveCriticalSection(&sio_mt[c].csSendData);
			
			if(sio[c].irq_enable & 0x02) {
				sio_update_irq(c);
			}
		}
		break;
	case 1:
		if(sio[c].selector & 0x80) {
			if(sio[c].divisor.b.h != data) {
				EnterCriticalSection(&sio_mt[c].csLineCtrl);
				sio[c].divisor.b.h = data;
				LeaveCriticalSection(&sio_mt[c].csLineCtrl);
			}
		} else {
			if(sio[c].irq_enable != data) {
				sio[c].irq_enable = data;
				sio_update_irq(c);
			}
		}
		break;
#ifdef SUPPORT_UART
	case 2:
		{
			bool enable = ((data & 0x01) != 0);
			if(sio[c].fifo_enabled != enable) {
				sio[c].fifo_enabled = enable;
				EnterCriticalSection(&sio_mt[c].csRecvData);
				if(sio[c].recv_buffer != NULL) sio[c].recv_buffer->clear();
				sio[c].line_stat_buf &= ~0x01;
				LeaveCriticalSection(&sio_mt[c].csRecvData);
				
				EnterCriticalSection(&sio_mt[c].csSendData);
				if(sio[c].send_buffer != NULL) sio[c].send_buffer->clear();
				sio[c].line_stat_buf |= 0x60;
				LeaveCriticalSection(&sio_mt[c].csSendData);
			}
			if(data & 0x02) {
				EnterCriticalSection(&sio_mt[c].csRecvData);
				if(sio[c].recv_buffer != NULL) sio[c].recv_buffer->clear();
				sio[c].line_stat_buf &= ~0x01;
				LeaveCriticalSection(&sio_mt[c].csRecvData);
			}
			if(data & 0x04) {
				EnterCriticalSection(&sio_mt[c].csSendData);
				if(sio[c].send_buffer != NULL) sio[c].send_buffer->clear();
				sio[c].line_stat_buf |= 0x60;
				LeaveCriticalSection(&sio_mt[c].csSendData);
			}
			if(sio[c].fifo_enabled) {
				switch(data & 0xc0) {
				case 0x00: sio[c].rx_trigger_level = 1;  break;
				case 0x40: sio[c].rx_trigger_level = 4;  break;
				case 0x80: sio[c].rx_trigger_level = 8;  break;
				case 0xc0: sio[c].rx_trigger_level = 14; break;
				}
			} else {
				sio[c].rx_trigger_level = 1;
			}
			sio_update_irq(c);
		}
		break;
#endif
	case 3:
		{
			UINT8 line_ctrl = data & 0x3f;
			bool set_brk = ((data & 0x40) != 0);
			
			if(sio[c].line_ctrl != line_ctrl) {
				EnterCriticalSection(&sio_mt[c].csLineCtrl);
				sio[c].line_ctrl = line_ctrl;
				LeaveCriticalSection(&sio_mt[c].csLineCtrl);
			}
			if(sio[c].set_brk != set_brk) {
				EnterCriticalSection(&sio_mt[c].csSetBreak);
				sio[c].set_brk = set_brk;
				LeaveCriticalSection(&sio_mt[c].csSetBreak);
				
				// wait until break signal is set
				DWORD timeout = timeGetTime() + 1000;
				while(sio[c].prev_set_brk != sio[c].set_brk && timeGetTime() < timeout) {
					Sleep(10);
				}
			}
		}
		sio[c].selector = data;
		break;
	case 4:
		if(sio[c].modem_ctrl != data) {
			UINT8 data_changed = sio[c].modem_ctrl ^ data;
			
			if((sio[c].modem_ctrl & 0x03) == 0x03 && (data & 0x03) == 0x01) {
				// hack: wait until send buffer is empty
				sio_wait_sending_complete(c);
			}
			EnterCriticalSection(&sio_mt[c].csModemCtrl);
			sio[c].set_dtr = ((data & 0x01) != 0);
			sio[c].set_rts = ((data & 0x02) != 0);
			sio[c].modem_ctrl = data;
			LeaveCriticalSection(&sio_mt[c].csModemCtrl);
			
			if(data_changed & 0x03) {
				// wait until DTR/RTS signals are set
				DWORD timeout = timeGetTime() + 1000;
				while((sio[c].prev_set_dtr != sio[c].set_dtr || sio[c].prev_set_rts != sio[c].set_rts) && timeGetTime() < timeout) {
					Sleep(10);
				}
			}
		}
		break;
	case 7:
		sio[c].scratch = data;
		break;
	}
}

UINT8 sio_read(int c, UINT32 addr)
{
	switch(addr & 7) {
	case 0:
		if(sio[c].selector & 0x80) {
			return(sio[c].divisor.b.l);
		} else {
			EnterCriticalSection(&sio_mt[c].csRecvData);
			UINT8 data = 0;
			if(sio[c].recv_buffer != NULL) {
				data = sio[c].recv_buffer->read();
			}
			// data is not ready
			sio[c].line_stat_buf &= ~0x01;
			LeaveCriticalSection(&sio_mt[c].csRecvData);
			
			if(sio[c].irq_enable & 0x01) {
				sio_update_irq(c);
			}
			return(data);
		}
	case 1:
		if(sio[c].selector & 0x80) {
			return(sio[c].divisor.b.h);
		} else {
			return(sio[c].irq_enable);
		}
	case 2:
#ifdef SUPPORT_UART
		return(sio[c].irq_identify | (sio[c].fifo_enabled ? 0xc0 : 0x00));
#else
		return(sio[c].irq_identify);
#endif
	case 3:
		return(sio[c].selector);
	case 4:
		return(sio[c].modem_ctrl);
	case 5:
		{
			EnterCriticalSection(&sio_mt[c].csLineStat);
			UINT8 val = sio[c].line_stat_err | sio[c].line_stat_buf;
			sio[c].line_stat_err = 0x00;
			LeaveCriticalSection(&sio_mt[c].csLineStat);
			
			bool state_changed = false;
			
			if((sio[c].line_stat_buf & 0x60) == 0x00) {
				EnterCriticalSection(&sio_mt[c].csSendData);
				if(sio[c].send_buffer != NULL && !sio[c].send_buffer_full()) {
					// transmitter holding register will be empty first
					if(sio[c].irq_enable & 0x02) {
						state_changed = true;
					}
					sio[c].line_stat_buf |= 0x20;
				}
				LeaveCriticalSection(&sio_mt[c].csSendData);
			} else if((sio[c].line_stat_buf & 0x60) == 0x20) {
				// transmitter shift register will be empty later
				sio[c].line_stat_buf |= 0x40;
			}
			if(!(sio[c].line_stat_buf & 0x01)) {
				EnterCriticalSection(&sio_mt[c].csRecvData);
				if(sio[c].recv_buffer != NULL && !sio[c].recv_buffer->empty()) {
					// data is ready
					if(sio[c].irq_enable & 0x01) {
						state_changed = true;
					}
					sio[c].line_stat_buf |= 0x01;
				}
				LeaveCriticalSection(&sio_mt[c].csRecvData);
			}
			if(state_changed) {
				sio_update_irq(c);
			}
			return(val);
		}
	case 6:
		{
			EnterCriticalSection(&sio_mt[c].csModemStat);
			UINT8 val = sio[c].modem_stat;
			sio[c].modem_stat &= 0xf0;
			sio[c].prev_modem_stat = sio[c].modem_stat;
			LeaveCriticalSection(&sio_mt[c].csModemStat);
			
			if(sio[c].modem_ctrl & 0x10) {
				// loop-back
				val &= 0x0f;
				val |= (sio[c].modem_ctrl & 0x0c) << 4;
				val |= (sio[c].modem_ctrl & 0x01) << 5;
				val |= (sio[c].modem_ctrl & 0x02) << 3;
			}
			return(val);
		}
	case 7:
		return(sio[c].scratch);
	}
	return(0xff);
}

void sio_update(int c)
{
	if((sio[c].line_stat_buf & 0x60) == 0x00) {
		EnterCriticalSection(&sio_mt[c].csSendData);
		if(sio[c].send_buffer != NULL && !sio[c].send_buffer_full()) {
			// transmitter holding/shift registers will be empty
			sio[c].line_stat_buf |= 0x60;
		}
		LeaveCriticalSection(&sio_mt[c].csSendData);
	} else if((sio[c].line_stat_buf & 0x60) == 0x20) {
		// transmitter shift register will be empty
		sio[c].line_stat_buf |= 0x40;
	}
	if(!(sio[c].line_stat_buf & 0x01)) {
		EnterCriticalSection(&sio_mt[c].csRecvData);
		if(sio[c].recv_buffer != NULL && !sio[c].recv_buffer->empty()) {
			// data is ready
			sio[c].line_stat_buf |= 0x01;
		}
		LeaveCriticalSection(&sio_mt[c].csRecvData);
	}
	sio_update_irq(c);
}

void sio_update_irq(int c)
{
	int level = -1;
	
	if(sio[c].irq_enable & 0x08) {
		EnterCriticalSection(&sio_mt[c].csModemStat);
		if((sio[c].modem_stat & 0x0f) != 0) {
			level = 0;
		}
		EnterCriticalSection(&sio_mt[c].csModemStat);
	}
	if(sio[c].irq_enable & 0x02) {
		if(sio[c].line_stat_buf & 0x20) {
			level = 1;
		}
	}
	if(sio[c].irq_enable & 0x01) {
		if(sio[c].line_stat_buf & 0x01) {
			level = 2;
		}
	}
	if(sio[c].irq_enable & 0x04) {
		EnterCriticalSection(&sio_mt[c].csLineStat);
		if(sio[c].line_stat_err != 0) {
			level = 3;
		}
		LeaveCriticalSection(&sio_mt[c].csLineStat);
	}
	
	// COM1 and COM3 shares IRQ 4, COM2 and COM4 shares IRQ 3
	if(level != -1) {
		sio[c].irq_identify = level << 1;
		pic_req(0, (c == 0 || c == 2) ? 4 : 3, 1);
	} else {
		sio[c].irq_identify = 1;
		pic_req(0, (c == 0 || c == 2) ? 4 : 3, 0);
	}
}

DWORD WINAPI sio_thread(void *lpx)
{
	volatile sio_t *p = (sio_t *)lpx;
	sio_mt_t *q = &sio_mt[p->channel];
	
	char name[] = "COM1";
	name[3] = '0' + sio_port_number[p->channel];
	HANDLE hComm = NULL;
	COMMPROP commProp = {0};
	DCB dcb;
	DWORD dwSettableBaud = 0xffb; // 75, 110, 150, 300, 600, 1200, 1800, 2400, 4800, 7200, and 9600bps
	BYTE bytBuffer[SIO_BUFFER_SIZE];
	int loop = 0;
	
	if((hComm = CreateFileA(name, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, 0, NULL)) != INVALID_HANDLE_VALUE) {
		if(GetCommProperties(hComm, &commProp)) {
			dwSettableBaud = commProp.dwSettableBaud;
		}
		EscapeCommFunction(hComm, CLRBREAK);
//		EscapeCommFunction(hComm, SETRTS);
//		EscapeCommFunction(hComm, SETDTR);
		
		while(!msdos_exit) {
			// setup comm port
			bool comm_state_changed = false;
			
			EnterCriticalSection(&q->csLineCtrl);
			if((p->prev_divisor != p->divisor.w || p->prev_line_ctrl != p->line_ctrl
#ifdef SUPPORT_FOSSIL
				|| p->prev_flow_ctrl != p->flow_ctrl
#endif
			) && p->divisor.w != 0) {
				p->prev_divisor = p->divisor.w;
				p->prev_line_ctrl = p->line_ctrl;
#ifdef SUPPORT_FOSSIL
				p->prev_flow_ctrl = p->flow_ctrl;
#endif
				comm_state_changed = true;
			}
			LeaveCriticalSection(&q->csLineCtrl);
			
			if(comm_state_changed) {
				if(GetCommState(hComm, &dcb)) {
//					dcb.BaudRate = min(9600, 115200 / p->prev_divisor);
					DWORD baud = 115200 / p->prev_divisor;
					dcb.BaudRate = 9600; // default
					
					if((dwSettableBaud & BAUD_075   ) && baud >= 75    ) dcb.BaudRate = 75;
					if((dwSettableBaud & BAUD_110   ) && baud >= 110   ) dcb.BaudRate = 110;
					// 134.5bps is not supported ???
//					if((dwSettableBaud & BAUD_134_5 ) && baud >= 134.5 ) dcb.BaudRate = 134.5;
					if((dwSettableBaud & BAUD_150   ) && baud >= 150   ) dcb.BaudRate = 150;
					if((dwSettableBaud & BAUD_300   ) && baud >= 300   ) dcb.BaudRate = 300;
					if((dwSettableBaud & BAUD_600   ) && baud >= 600   ) dcb.BaudRate = 600;
					if((dwSettableBaud & BAUD_1200  ) && baud >= 1200  ) dcb.BaudRate = 1200;
					if((dwSettableBaud & BAUD_1800  ) && baud >= 1800  ) dcb.BaudRate = 1800;
					if((dwSettableBaud & BAUD_2400  ) && baud >= 2400  ) dcb.BaudRate = 2400;
					if((dwSettableBaud & BAUD_4800  ) && baud >= 4800  ) dcb.BaudRate = 4800;
					if((dwSettableBaud & BAUD_7200  ) && baud >= 7200  ) dcb.BaudRate = 7200;
					if((dwSettableBaud & BAUD_9600  ) && baud >= 9600  ) dcb.BaudRate = 9600;
#ifdef SUPPORT_FOSSIL
					if((dwSettableBaud & BAUD_14400 ) && baud >= 14400 ) dcb.BaudRate = 14400;
					if((dwSettableBaud & BAUD_19200 ) && baud >= 19200 ) dcb.BaudRate = 19200;
					if((dwSettableBaud & BAUD_38400 ) && baud >= 38400 ) dcb.BaudRate = 38400;
					if((dwSettableBaud & BAUD_57600 ) && baud >= 57600 ) dcb.BaudRate = 57600;
					if((dwSettableBaud & BAUD_115200) && baud >= 115200) dcb.BaudRate = 115200;
#endif
					
					switch(p->prev_line_ctrl & 0x03) {
					case 0x00: dcb.ByteSize = 5; break;
					case 0x01: dcb.ByteSize = 6; break;
					case 0x02: dcb.ByteSize = 7; break;
					case 0x03: dcb.ByteSize = 8; break;
					}
					switch(p->prev_line_ctrl & 0x04) {
					case 0x00: dcb.StopBits = ONESTOPBIT; break;
					case 0x04: dcb.StopBits = (dcb.ByteSize == 5) ? ONE5STOPBITS : TWOSTOPBITS; break;
					}
					switch(p->prev_line_ctrl & 0x38) {
					case 0x08: dcb.Parity = ODDPARITY;   break;
					case 0x18: dcb.Parity = EVENPARITY;  break;
					case 0x28: dcb.Parity = MARKPARITY;  break;
					case 0x38: dcb.Parity = SPACEPARITY; break;
					default:   dcb.Parity = NOPARITY;    break;
					}
					dcb.fBinary = TRUE;
					dcb.fParity = (dcb.Parity != NOPARITY);
#if 1
					// I don't use the hardware flow control, and check DSR and CTS by software to do flow control
					if(sio_dsr_flow_ctrl) {
						dcb.fOutxDsrFlow = FALSE;//TRUE;
						dcb.fDtrControl = p->prev_set_dtr ? DTR_CONTROL_ENABLE : DTR_CONTROL_DISABLE;
					} else {
						dcb.fOutxDsrFlow = FALSE;
						dcb.fDtrControl = DTR_CONTROL_ENABLE;
					}
#ifdef SUPPORT_FOSSIL
					if(sio_cts_flow_ctrl || (p->fossil && (p->prev_flow_ctrl & 0x02) != 0)) {
#else
					if(sio_cts_flow_ctrl) {
#endif
						dcb.fOutxCtsFlow = FALSE;//TRUE;
						dcb.fRtsControl = p->prev_set_rts ? RTS_CONTROL_ENABLE : RTS_CONTROL_DISABLE;
					} else {
						dcb.fOutxCtsFlow = FALSE;
						dcb.fRtsControl = RTS_CONTROL_ENABLE;
					}
#else
					dcb.fOutxCtsFlow = dcb.fOutxDsrFlow = TRUE;
					dcb.fDtrControl = DTR_CONTROL_HANDSHAKE;
					dcb.fRtsControl = RTS_CONTROL_HANDSHAKE;
#endif
					dcb.fDsrSensitivity = FALSE;//TRUE;
					dcb.fTXContinueOnXoff = TRUE;
#ifdef SUPPORT_FOSSIL
					dcb.fOutX = (p->fossil && (p->prev_flow_ctrl & 0x01) != 0) ? TRUE : FALSE;
					dcb.fInX  = (p->fossil && (p->prev_flow_ctrl & 0x08) != 0) ? TRUE : FALSE;
#else
					dcb.fOutX = dcb.fInX = FALSE;
#endif
					dcb.fErrorChar = FALSE;
					dcb.fNull = FALSE;
					dcb.fAbortOnError = FALSE;
					
					SetCommState(hComm, &dcb);
				}
				
				// check again to apply all comm state changes
				Sleep(10);
				continue;
			}
			
			// set comm pins
#ifdef SUPPORT_FOSSIL
			bool cur_cts_flow_ctrl = sio_cts_flow_ctrl || (p->fossil && (p->prev_flow_ctrl & 0x02) != 0);
#else
			bool cur_cts_flow_ctrl = sio_cts_flow_ctrl;
#endif
			EnterCriticalSection(&q->csSetBreak);
			if(p->prev_set_brk != p->set_brk) {
				if(p->set_brk) {
					EscapeCommFunction(hComm, SETBREAK);
					p->set_brk_time = timeGetTime();
				} else {
					// keep break for at least 200msec
					UINT32 cur_time = timeGetTime();
					if(p->set_brk_time + 200 > cur_time) {
						Sleep(p->set_brk_time + 200 - cur_time);
					}
					EscapeCommFunction(hComm, CLRBREAK);
				}
				p->prev_set_brk = p->set_brk;
			}
			LeaveCriticalSection(&q->csSetBreak);
			
			EnterCriticalSection(&q->csModemCtrl);
			if(p->prev_set_dtr != p->set_dtr) {
				if(sio_dsr_flow_ctrl) {
					if(p->set_dtr) {
						EscapeCommFunction(hComm, SETDTR);
					} else {
						EscapeCommFunction(hComm, CLRDTR);
					}
				}
				p->prev_set_dtr = p->set_dtr;
			}
			if(p->prev_set_rts != p->set_rts) {
				if(cur_cts_flow_ctrl) {
					if(p->set_rts) {
						EscapeCommFunction(hComm, SETRTS);
					} else {
						EscapeCommFunction(hComm, CLRRTS);
					}
				}
				p->prev_set_rts = p->set_rts;
			}
			LeaveCriticalSection(&q->csModemCtrl);
			
			// get comm pins
			DWORD dwModemStat = 0;
			
			if(GetCommModemStatus(hComm, &dwModemStat)) {
				EnterCriticalSection(&q->csModemStat);
				if(!sio_dsr_flow_ctrl) {
					if(p->prev_set_dtr) {
						dwModemStat |= MS_DSR_ON;
					} else {
						dwModemStat &= ~MS_DSR_ON;
					}
				}
				if(!cur_cts_flow_ctrl) {
					if(p->prev_set_rts) {
						dwModemStat |= MS_CTS_ON;
					} else {
						dwModemStat &= ~MS_CTS_ON;
					}
				}
				if(dwModemStat & MS_RLSD_ON) {
					p->modem_stat |= 0x80;
				} else {
					p->modem_stat &= ~0x80;
				}
				if(dwModemStat & MS_RING_ON) {
					p->modem_stat |= 0x40;
				} else {
					p->modem_stat &= ~0x40;
				}
				if(dwModemStat & MS_DSR_ON) {
					p->modem_stat |= 0x20;
				} else {
					p->modem_stat &= ~0x20;
				}
				if(dwModemStat & MS_CTS_ON) {
					p->modem_stat |= 0x10;
				} else {
					p->modem_stat &= ~0x10;
				}
				if((p->prev_modem_stat & 0x80) != (p->modem_stat & 0x80)) {
					p->modem_stat |= 0x08;
				}
				if((p->prev_modem_stat & 0x40) && !(p->modem_stat & 0x40)) {
					p->modem_stat |= 0x04;
				}
				if((p->prev_modem_stat & 0x20) != (p->modem_stat & 0x20)) {
					p->modem_stat |= 0x02;
				}
				if((p->prev_modem_stat & 0x10) != (p->modem_stat & 0x10)) {
					p->modem_stat |= 0x01;
				}
				LeaveCriticalSection(&q->csModemStat);
			}
			
			// send data
			EnterCriticalSection(&q->csModemCtrl);
			bool loop_back = ((p->modem_ctrl & 0x10) != 0);
			LeaveCriticalSection(&q->csModemCtrl);
			
			bool suspended = false;
			
			if(!loop_back) {
				// check DSR and CTS by software to do flow control
				if(p->prev_set_brk) suspended = true;
				if(sio_dsr_flow_ctrl && !(p->modem_stat & 0x20)) suspended = true;
				if(cur_cts_flow_ctrl && !(p->modem_stat & 0x10)) suspended = true;
			}
#ifdef SUPPORT_FOSSIL
			if(p->fossil && p->tx_disabled) suspended = true;
#endif
			if(!suspended) {
				DWORD dwSend = 0;
				DWORD dwWritten = 0;
				
				EnterCriticalSection(&q->csSendData);
				while(p->send_buffer != NULL && dwSend < (DWORD)p->send_buffer->count()) {
					bytBuffer[dwSend] = p->send_buffer->read_not_remove((int)dwSend);
					dwSend++;
				}
				LeaveCriticalSection(&q->csSendData);
				
				if(dwSend != 0) {
					if(loop_back) {
						EnterCriticalSection(&q->csRecvData);
						if(p->recv_buffer != NULL) {
							while(dwSend != 0 && !p->recv_buffer->full()) {
								dwSend--;
								BYTE data = bytBuffer[dwWritten++];
								p->recv_buffer->write(data);
							}
						}
						LeaveCriticalSection(&q->csRecvData);
					} else {
						WriteFile(hComm, bytBuffer, dwSend, &dwWritten, NULL);
					}
					if(dwWritten != 0) {
						EnterCriticalSection(&q->csSendData);
						for(int i = 0; i < dwWritten; i++) {
							p->send_buffer->read();
						}
						LeaveCriticalSection(&q->csSendData);
					}
				}
			}
			
			// get line status and recv data
			DWORD dwLineStat = 0;
			COMSTAT comStat;
			
			if(ClearCommError(hComm, &dwLineStat, &comStat)) {
				EnterCriticalSection(&q->csLineStat);
				if(dwLineStat & CE_BREAK) {
					p->line_stat_err |= 0x10;
				}
				if(dwLineStat & CE_FRAME) {
					p->line_stat_err |= 0x08;
				}
				if(dwLineStat & CE_RXPARITY) {
					p->line_stat_err |= 0x04;
				}
				if(dwLineStat & CE_OVERRUN) {
					p->line_stat_err |= 0x02;
				}
				LeaveCriticalSection(&q->csLineStat);
				
				if(comStat.cbInQue != 0) {
					DWORD dwRecv = 0;
					DWORD dwRead = 0;
					
					EnterCriticalSection(&q->csRecvData);
					if(p->recv_buffer != NULL) {
						dwRecv = min(comStat.cbInQue, p->recv_buffer->remain());
					}
					LeaveCriticalSection(&q->csRecvData);
					
					if(dwRecv != 0) {
						if(ReadFile(hComm, bytBuffer, dwRecv, &dwRead, NULL) && dwRead != 0) {
							EnterCriticalSection(&q->csRecvData);
							if(p->recv_buffer != NULL) {
								for(int i = 0; i < dwRead; i++) {
									p->recv_buffer->write(bytBuffer[i]);
								}
							}
							LeaveCriticalSection(&q->csRecvData);
						}
					}
				}
			}
			if((loop = (loop + 1) & 15) == 15) {
				Sleep(10);
			} else {
				Sleep(0);
			}
		}
		CloseHandle(hComm);
	}
	return(0);
}

bool sio_wait_sending_complete(int c)
{
	if(sio_port_number[c] == 0) {
		return(true);
	}
#ifdef SUPPORT_FOSSIL
	bool cur_cts_flow_ctrl = sio_cts_flow_ctrl || (sio[c].fossil && (sio[c].prev_flow_ctrl & 0x02) != 0);
#else
	bool cur_cts_flow_ctrl = sio_cts_flow_ctrl;
#endif
	bool empty = true;
	bool suspended = false;
	
	if(sio[c].send_buffer != NULL) {
		EnterCriticalSection(&sio_mt[c].csSendData);
		empty = sio[c].send_buffer->empty();
		LeaveCriticalSection(&sio_mt[c].csSendData);
		
		if(!empty) {
			if(sio_dsr_flow_ctrl || cur_cts_flow_ctrl) {
				EnterCriticalSection(&sio_mt[c].csModemStat);
				if(sio_dsr_flow_ctrl && !(sio[c].modem_stat & 0x20)) suspended = true;
				if(cur_cts_flow_ctrl && !(sio[c].modem_stat & 0x10)) suspended = true;
				LeaveCriticalSection(&sio_mt[c].csModemStat);
			}
			EnterCriticalSection(&sio_mt[c].csSetBreak);
			if(sio[c].prev_set_brk) suspended = true;
			LeaveCriticalSection(&sio_mt[c].csSetBreak);
#ifdef SUPPORT_FOSSIL
			if(sio[c].fossil && sio[c].tx_disabled) suspended = true;
#endif
			
			DWORD timeout = timeGetTime() + 5000;
			
			while(!empty && !suspended && timeGetTime() < timeout) {
				Sleep(10);
				
				EnterCriticalSection(&sio_mt[c].csSendData);
				empty = sio[c].send_buffer->empty();
				LeaveCriticalSection(&sio_mt[c].csSendData);
				
				if(sio_dsr_flow_ctrl || cur_cts_flow_ctrl) {
					EnterCriticalSection(&sio_mt[c].csModemStat);
					if(sio_dsr_flow_ctrl && !(sio[c].modem_stat & 0x20)) suspended = true;
					if(cur_cts_flow_ctrl && !(sio[c].modem_stat & 0x10)) suspended = true;
					LeaveCriticalSection(&sio_mt[c].csModemStat);
				}
				EnterCriticalSection(&sio_mt[c].csSetBreak);
				if(sio[c].prev_set_brk) suspended = true;
				LeaveCriticalSection(&sio_mt[c].csSetBreak);
#ifdef SUPPORT_FOSSIL
				if(sio[c].fossil && sio[c].tx_disabled) suspended = true;
#endif
			}
		}
	}
	return(empty);
}

// CMOS

void cmos_init()
{
	memset(cmos, 0, sizeof(cmos));
	cmos_addr = 0;
	
	// from DOSBox
	cmos_write(0x0a, 0x26);
	cmos_write(0x0b, 0x02);
	cmos_write(0x0d, 0x80);
}

void cmos_write(int addr, UINT8 val)
{
	cmos[addr & 0x7f] = val;
}

#define CMOS_GET_TIME() { \
	UINT32 cur_sec = timeGetTime() / 1000 ; \
	if(prev_sec != cur_sec) { \
		MyGetLocalTime(&time); \
		prev_sec = cur_sec; \
	} \
}
#define CMOS_BCD(v) ((cmos[0x0b] & 4) ? (v) : to_bcd(v))

UINT8 cmos_read(int addr)
{
	static SYSTEMTIME time;
	static UINT32 prev_sec = 0;
	
	switch(addr & 0x7f) {
	case 0x00: CMOS_GET_TIME(); return(CMOS_BCD(time.wSecond));
	case 0x02: CMOS_GET_TIME(); return(CMOS_BCD(time.wMinute));
	case 0x04: CMOS_GET_TIME(); return(CMOS_BCD(time.wHour));
	case 0x06: CMOS_GET_TIME(); return(time.wDayOfWeek + 1);
	case 0x07: CMOS_GET_TIME(); return(CMOS_BCD(time.wDay));
	case 0x08: CMOS_GET_TIME(); return(CMOS_BCD(time.wMonth));
	case 0x09: CMOS_GET_TIME(); return(CMOS_BCD(time.wYear));
//	case 0x0a: return((cmos[0x0a] & 0x7f) | ((timeGetTime() % 1000) < 2 ? 0x80 : 0));	// 2msec
	case 0x0a: return((cmos[0x0a] & 0x7f) | ((timeGetTime() % 1000) < 20 ? 0x80 : 0));	// precision of timeGetTime() may not be 1msec
	case 0x15: return((MEMORY_END >> 10) & 0xff);
	case 0x16: return((MEMORY_END >> 18) & 0xff);
	case 0x17: return(((MAX_MEM - 0x100000) >> 10) & 0xff);
	case 0x18: return(((MAX_MEM - 0x100000) >> 18) & 0xff);
	case 0x30: return(((MAX_MEM - 0x100000) >> 10) & 0xff);
	case 0x31: return(((MAX_MEM - 0x100000) >> 18) & 0xff);
	case 0x32: CMOS_GET_TIME(); return(CMOS_BCD(time.wYear / 100));
	}
	return(cmos[addr & 0x7f]);
}

// keyboard (A20)

void kbd_init()
{
	kbd_data = kbd_command = 0;
	kbd_status = 0x18;
	key_port_has_key = false;
}

void kbd_reset()
{
	if((cmos[0x0f] & 0x7f) == 9) {
		CPU_RESET();
		CPU_LOAD_SREG(CPU_SS_INDEX, *(UINT16 *)(mem + 0x469));
		CPU_SP = *(UINT16 *)(mem + 0x467);
		CPU_LOAD_SREG(CPU_ES_INDEX, CPU_POP());
		CPU_LOAD_SREG(CPU_DS_INDEX, CPU_POP());
		CPU_DI = CPU_POP();
		CPU_SI = CPU_POP();
		CPU_BP = CPU_POP();
		CPU_POP();
		CPU_BX = CPU_POP();
		CPU_DX = CPU_POP();
		CPU_CX = CPU_POP();
		CPU_AX = CPU_POP();
		CPU_IRET();
	} else {
		if((cmos[0x0f] & 0x7f) == 5) {
			// reset pic
			pic_init();
			pic[0].irr = pic[1].irr = 0x00;
			pic[0].imr = pic[1].imr = 0xff;
		}
		CPU_RESET();
		UINT16 address = *(UINT16 *)(mem + 0x467);
		UINT16 selector = *(UINT16 *)(mem + 0x469);
		CPU_JMP_FAR(selector, address);
	}
}

UINT8 kbd_read_data()
{
	UINT8 data = kbd_data;
	kbd_data = 0;
	kbd_status &= ~1;
	key_port_read = true;
	return(data);
}

void kbd_write_data(UINT8 val)
{
	switch(kbd_command) {
	case 0x00:
		switch(val) {
		case 0xed:
		case 0xf3:
			kbd_command = val;
		default:
			kbd_data = 0xfa;
			kbd_status |= 1;
			key_port_has_key = false;
			break;
		}
		break;
	case 0xd1:
		CPU_A20_LINE((val >> 1) & 1);
		kbd_command = 0;
		break;
	case 0xed:
		kbd_command = 0;
		break;
	case 0xf3:
		kbd_command = 0;
		kbd_data = 0xfa;
		kbd_status |= 1;
		key_port_has_key = false;
		break;
	}
	kbd_status &= ~8;
}

UINT8 kbd_read_status()
{
	return(kbd_status);
}

void kbd_write_command(UINT8 val)
{
	switch(val) {
	case 0xd0:
		kbd_data = ((CPU_ADRSMASK >> 19) & 2) | 1;
		kbd_status |= 1;
		key_port_has_key = false;
		break;
	case 0xd1:
		kbd_command = val;
		break;
	case 0xdd:
		CPU_A20_LINE(0);
		break;
	case 0xdf:
		CPU_A20_LINE(1);
		break;
	case 0xf0: case 0xf1: case 0xf2: case 0xf3: case 0xf4: case 0xf5: case 0xf6: case 0xf7:
	case 0xf8: case 0xf9: case 0xfa: case 0xfb: case 0xfc: case 0xfd: case 0xfe: case 0xff:
		if(!(val & 1)) {
			kbd_reset();
		}
		CPU_A20_LINE((val >> 1) & 1);
		break;
	}
	kbd_status |= 8;
}

// beep

#define BEEP_SAMPLE_RATE 16000
#define BEEP_BUFLEN_SECS 1

void beep_init()
{
	hwo = NULL;
	ZeroMemory(&wfe, sizeof(wfe));
	ZeroMemory(whdr, sizeof(whdr));
	beep_freq = 0;
	beep_playing = false;
}

void beep_finish()
{
	beep_release();
}

void beep_release()
{
	void *buf = (void *)whdr[0].lpData;
	
	if(hwo != NULL) {
		if(beep_playing) {
			whdr[0].dwUser = 1; // stop
			waveOutReset(hwo);
		}
		waveOutUnprepareHeader(hwo, &whdr[0], sizeof(WAVEHDR));
		waveOutUnprepareHeader(hwo, &whdr[1], sizeof(WAVEHDR));
		waveOutClose(hwo);
	}
	if(buf) {
		free(buf);
	}
}

void CALLBACK WaveOutProc(HWAVEOUT hWaveOut, UINT msg, DWORD_PTR dwInstance, DWORD_PTR dwParam1, DWORD_PTR dwParam2)
{
	if(msg == WOM_DONE && whdr[0].dwUser == 0) {
		waveOutWrite(hWaveOut, (LPWAVEHDR)dwParam1, sizeof(WAVEHDR));
	}
}

void beep_update()
{
	double freq = 0;
	
	if((system_port & 3) == 3 && pit[2].mode == 3) {
		if(!pit[2].low_write && !pit[2].high_write) {
			freq = (double)PIT_FREQ / PIT_COUNT_VALUE(2);
		} else {
			freq = beep_freq;
		}
	}
	if(freq >= 20 && freq <= (BEEP_SAMPLE_RATE / 2)) {
		if(hwo == NULL) {
			wfe.wFormatTag = WAVE_FORMAT_PCM;
			wfe.nChannels = 1;
			wfe.wBitsPerSample = 8;
			wfe.nBlockAlign = wfe.nChannels * wfe.wBitsPerSample / 8;
			wfe.nSamplesPerSec = BEEP_SAMPLE_RATE;
			wfe.nAvgBytesPerSec = wfe.nSamplesPerSec * wfe.nBlockAlign;
			if(waveOutOpen(&hwo, WAVE_MAPPER, &wfe, (DWORD_PTR)WaveOutProc, 0, CALLBACK_FUNCTION) == MMSYSERR_NOERROR && hwo != NULL) {
				if((whdr[0].lpData = (LPSTR)malloc(wfe.nAvgBytesPerSec * BEEP_BUFLEN_SECS * 2)) != NULL) {
					whdr[1].lpData = (LPSTR)((BYTE *)whdr[0].lpData + wfe.nAvgBytesPerSec * BEEP_BUFLEN_SECS);
					for(int i = 0; i < 2; i++) {
						whdr[i].dwBufferLength = wfe.nAvgBytesPerSec * BEEP_BUFLEN_SECS;
						whdr[i].dwFlags = WHDR_BEGINLOOP | WHDR_ENDLOOP;
						whdr[i].dwLoops = 1;
						waveOutPrepareHeader(hwo, &whdr[i], sizeof(WAVEHDR));
					}
				}
			}
		}
		if(beep_freq != freq) {
			if(whdr[0].lpData != NULL) {
				int num = (int)((double)wfe.nAvgBytesPerSec * BEEP_BUFLEN_SECS * 2 / (BEEP_SAMPLE_RATE / freq) + 0.5);
				int len = (1024 * wfe.nAvgBytesPerSec * BEEP_BUFLEN_SECS * 2) / num;
				int half = len / 2, val = len, remain;
				BYTE *lpWave = (BYTE *)whdr[0].lpData;
				
				for(int i = 0; i < wfe.nAvgBytesPerSec * BEEP_BUFLEN_SECS * 2; i++) {
					if(val < half) {
						if((remain = half - val) < 1024) {
							lpWave[i] = 128 + ((128 * remain) >> 10) - 64;
						} else {
							lpWave[i] = 128 + 64;
						}
					} else {
						if((remain = len - val) < 1024) {
							lpWave[i] = 128 - ((128 * remain) >> 10) + 64;
						} else {
							lpWave[i] = 128 - 64;
						}
					}
					if((val -= 1024) <= 0) {
						val += len;
					}
				}
			}
			beep_freq = freq;
		}
		if(!beep_playing) {
			if(hwo != NULL) {
				whdr[0].dwUser = 0; // play
				waveOutWrite(hwo, &whdr[0], sizeof(WAVEHDR));
				waveOutWrite(hwo, &whdr[1], sizeof(WAVEHDR));
			}
			beep_playing = true;
		}
	} else {
		if(beep_playing) {
			if(hwo != NULL) {
				whdr[0].dwUser = 1; // stop
				waveOutReset(hwo);
			}
			beep_playing = false;
		}
	}
}

// CRTC

void crtc_write_addr(UINT8 data)
{
	crtc_addr = data;
}

void crtc_write_data(UINT8 data)
{
	if(crtc_addr < 25) {
		if(crtc_regs[crtc_addr] != data) {
			crtc_regs[crtc_addr] = data;
			crtc_changed[crtc_addr] = 1;
		}
	}
}

UINT8 crtc_read_data()
{
	if(crtc_addr < 25) {
		return crtc_regs[crtc_addr];
	}
	return 0xff;
}

// VGA

void vga_write_attrib(UINT8 data)
{
	if(vga_attrib_mode) {
		// palette(index<16) cannot be written when bit5 is on
		if((vga_attrib_addr & 0x30) != 0x20) {
			vga_attrib_regs[vga_attrib_addr & 0x1f] = data;
		}
		vga_attrib_mode = 0;
	} else {
		vga_attrib_addr = data;
		vga_attrib_mode = 1;
	}
}

UINT8 vga_read_attrib()
{
	return vga_attrib_regs[vga_attrib_addr & 31];
}

void vga_write_seq_addr(UINT8 data)
{
	vga_seq_addr = data;
}

void vga_write_seq_data(UINT8 data)
{
	vga_seq_regs[(vga_seq_addr++) & 7] = data;
}

UINT8 vga_read_seq_data()
{
	return vga_seq_regs[(vga_seq_addr++) & 7];
}

void vga_write_pixel_mask(UINT8 data)
{
	vga_pixel_mask = data;
}

UINT8 vga_read_pixel_mask()
{
	return vga_pixel_mask;
}

UINT8 vga_read_dac_stat()
{
	return vga_dac_stat;
}

void vga_write_dac_addr(UINT32 port, UINT8 data)
{
	vga_dac_stat = port & 1;
	vga_dac_addr = data * 3;
}

void vga_write_dac_data(UINT8 data)
{
	vga_dac_regs[(vga_dac_addr++) % 0x300] = data;
}

UINT8 vga_read_dac_data()
{
	return vga_dac_regs[(vga_dac_addr++) % 0x300];
}

void vga_write_gfx_addr(UINT8 data)
{
	vga_gfx_addr = data;
}

void vga_write_gfx_data(UINT8 data)
{
	vga_gfx_regs[(vga_gfx_addr++) & 15] = data;
}

UINT8 vga_read_gfx_data()
{
	return vga_gfx_regs[(vga_gfx_addr++) & 15];
}

void vga_write_ctrl(UINT8 data)
{
	vga_ctrl = data;
}

UINT8 vga_read_ctrl()
{
	UINT8 val = vga_ctrl & 0x3e;
	
	if(mem[0x449] != 0x07) {
		val |= 0x01;
	}
	switch(get_scan_lines()) {
	case 350:
		val |= 0x80;
		break;
	case 400:
		val |= 0x40;
		break;
	case 480:
		val |= 0xc0;
		break;
	}
	return val;
}

UINT8 vga_read_status0()
{
	return 0x10; // color display
}

UINT8 mda_read_status()
{
	// 50Hz
	static int hblank = 0;
	UINT32 time = timeGetTime() % 20;
	
	hblank = (hblank + 1) & 7;
	
	vga_attrib_mode = 0;
	return((time < 4 ? 0x09 : 0) | (hblank < 6 ? 0 : 0x01));
}

UINT8 vga_read_status()
{
	// 60Hz
	static int hblank = 0;
	UINT32 time = timeGetTime() % (17 + 17 + 16); // 1000/60=16.67
	
	while(time >= 17) {
		time -= 17;
	}
	hblank = (hblank + 1) & 7;
	
	vga_attrib_mode = 0;
	return((time < 4 ? 0x09 : 0) | (hblank < 6 ? 0 : 0x01));
}

// I/O bus

// this is ugly patch for SW1US.EXE, it sometimes mistakely read/write 01h-10h for serial I/O
//#define SW1US_PATCH

UINT8 read_io_byte(UINT32 addr)
{
	check_bp(addr, &in_break_point, 1);
	UINT8 val = 0xff;
#ifdef SUPPORT_VDD
	if(!vdd_io_read(addr, 1, &val))
#endif
	switch(addr) {
#ifdef SW1US_PATCH
	case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08:
	case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x0f: case 0x10:
		val = sio_read(0, addr - 1);
		break;
#else
	case 0x00: case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07:
	case 0x08: case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x0f:
		val = dma_read(0, addr);
		break;
#endif
	case 0x20: case 0x21:
		val = pic_read(0, addr);
		break;
	case 0x40: case 0x41: case 0x42: case 0x43:
		val = pit_read(addr & 0x03);
		break;
	case 0x60:
		val = kbd_read_data();
		break;
	case 0x61:
		if(refresh_count > 0) {
			system_port ^= 0x10;
			refresh_count--;
		} else {
			REQUEST_HARDWRE_UPDATE();
		}
		val = system_port;
		system_port &= ~0x20;
		break;
	case 0x64:
		val = kbd_read_status();
		break;
	case 0x71:
		val = cmos_read(cmos_addr);
		break;
	case 0x81:
		val = dma_page_read(0, 2);
		break;
	case 0x82:
		val = dma_page_read(0, 3);
		break;
	case 0x83:
		val = dma_page_read(0, 1);
		break;
	case 0x87:
		val = dma_page_read(0, 0);
		break;
	case 0x89:
		val = dma_page_read(1, 2);
		break;
	case 0x8a:
		val = dma_page_read(1, 3);
		break;
	case 0x8b:
		val = dma_page_read(1, 1);
		break;
	case 0x8f:
		val = dma_page_read(1, 0);
		break;
	case 0x92:
		val = (CPU_ADRSMASK >> 19) & 2;
		break;
	case 0xa0: case 0xa1:
		val = pic_read(1, addr);
		break;
	case 0xc0: case 0xc2: case 0xc4: case 0xc6: case 0xc8: case 0xca: case 0xcc: case 0xce:
	case 0xd0: case 0xd2: case 0xd4: case 0xd6: case 0xd8: case 0xda: case 0xdc: case 0xde:
		val = dma_read(1, (addr - 0xc0) >> 1);
		break;
	case 0x278: case 0x279: case 0x27a:
		val = pio_read(1, addr);
		break;
	case 0x2e8: case 0x2e9: case 0x2ea: case 0x2eb: case 0x2ec: case 0x2ed: case 0x2ee: case 0x2ef:
		val = sio_read(3, addr);
		break;
	case 0x2f8: case 0x2f9: case 0x2fa: case 0x2fb: case 0x2fc: case 0x2fd: case 0x2fe: case 0x2ff:
		val = sio_read(1, addr);
		break;
	case 0x378: case 0x379: case 0x37a:
		val = pio_read(0, addr);
		break;
	case 0x3b1: case 0x3b3: case 0x3b5: case 0x3b7:
	case 0x3d5:
		val = crtc_read_data();
		break;
	case 0x3ba:
		val = mda_read_status();
		break;
	case 0x3c0: case 0x3c1:
		val = vga_read_attrib();
		break;
	case 0x3c2:
		val = vga_read_status0();
		break;
	case 0x3c4:
		val = vga_read_seq_data();
		break;
	case 0x3c6:
		val = vga_read_pixel_mask();
		break;
	case 0x3c7:
		val = vga_read_dac_stat();
		break;
	case 0x3c9:
		val = vga_read_dac_data();
		break;
	case 0x3cc:
		val = vga_read_ctrl();
		break;
	case 0x3cf:
		val = vga_read_seq_data();
		break;
	case 0x3da:
		val = vga_read_status();
		break;
	case 0x3bc: case 0x3bd: case 0x3be:
		val = pio_read(2, addr);
		break;
	case 0x3e8: case 0x3e9: case 0x3ea: case 0x3eb: case 0x3ec: case 0x3ed: case 0x3ee: case 0x3ef:
		val = sio_read(2, addr);
		break;
	case 0x3f8: case 0x3f9: case 0x3fa: case 0x3fb: case 0x3fc: case 0x3fd: case 0x3fe: case 0x3ff:
		val = sio_read(0, addr);
		break;
	default:
//		fatalerror("unknown inb %4x\n", addr);
		break;
	}
#ifdef ENABLE_DEBUG_IOPORT
	if(skip_debug_ioport == 0 && fp_debug_log != NULL) {
		fprintf(fp_debug_log, "inb %04X, %02X\n", addr, val);
	}
#endif
	return(val);
}

UINT16 read_io_word(UINT32 addr)
{
	check_bp(addr, &in_break_point, 2);
	UINT16 val = 0xffff;
#ifdef ENABLE_DEBUG_IOPORT
	skip_debug_ioport++;
#endif
#ifdef SUPPORT_VDD
	if(!vdd_io_read(addr, 2, &val))
#endif
	// if the bp hit above now_suspended will be true so it won't hit again in read_io_byte
	val = read_io_byte(addr) | (read_io_byte(addr + 1) << 8);
#ifdef ENABLE_DEBUG_IOPORT
	if(--skip_debug_ioport == 0 && fp_debug_log != NULL) {
		fprintf(fp_debug_log, "inw %04X, %04X\n", addr, val);
	}
#endif
	return(val);
}

UINT32 read_io_dword(UINT32 addr)
{
	check_bp(addr, &in_break_point, 4);
	DWORD val = 0xffffffff;
#ifdef ENABLE_DEBUG_IOPORT
	skip_debug_ioport++;
#endif
	// if the bp hit above now_suspended will be true so it won't hit again in read_io_byte/word
	if(addr & 1) {
		val = read_io_byte(addr) | (read_io_word(addr + 1) << 8) | (read_io_byte(addr + 3) << 24);
	} else {
		val = read_io_word(addr) | (read_io_word(addr + 2) << 16);
	}
#ifdef ENABLE_DEBUG_IOPORT
	if(--skip_debug_ioport == 0 && fp_debug_log != NULL) {
		fprintf(fp_debug_log, "inl %04X, %08X\n", addr, val);
	}
#endif
	return(val);
}

void write_io_byte(UINT32 addr, UINT8 val)
{
	check_bp(addr, &out_break_point, 1);
#ifdef ENABLE_DEBUG_IOPORT
	if(skip_debug_ioport == 0 && fp_debug_log != NULL) {
		if(!(use_service_thread && addr == 0xf7)) {
			fprintf(fp_debug_log, "outb %04X, %02X\n", addr, val);
		}
	}
#endif
#ifdef SUPPORT_VDD
	if(!vdd_io_write(addr, 1, val))
#endif
	switch(addr) {
#ifdef SW1US_PATCH
	case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07: case 0x08:
	case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x0f: case 0x10:
		sio_write(0, addr - 1, val);
		break;
#else
	case 0x00: case 0x01: case 0x02: case 0x03: case 0x04: case 0x05: case 0x06: case 0x07:
	case 0x08: case 0x09: case 0x0a: case 0x0b: case 0x0c: case 0x0d: case 0x0e: case 0x0f:
		dma_write(0, addr, val);
		break;
#endif
	case 0x20: case 0x21:
		pic_write(0, addr, val);
		break;
	case 0x40: case 0x41: case 0x42: case 0x43:
		pit_write(addr & 0x03, val);
		if(addr == 0x42 || addr == 0x43) {
			if((system_port & 3) == 3) beep_update();
		}
		break;
	case 0x60:
		kbd_write_data(val);
		break;
	case 0x61:
		if((system_port & 0x0f) != (val & 0x0f)) {
			bool changed = (((system_port & 3) == 3) != ((val & 3) == 3));
			system_port &= 0xf0;
			system_port |= val & 0x0f;
			if(changed) beep_update();
		}
		break;
	case 0x64:
		kbd_write_command(val);
		break;
	case 0x70:
		cmos_addr = val;
		break;
	case 0x71:
		cmos_write(cmos_addr, val);
		break;
	case 0x81:
		dma_page_write(0, 2, val);
	case 0x82:
		dma_page_write(0, 3, val);
	case 0x83:
		dma_page_write(0, 1, val);
	case 0x87:
		dma_page_write(0, 0, val);
	case 0x89:
		dma_page_write(1, 2, val);
	case 0x8a:
		dma_page_write(1, 3, val);
	case 0x8b:
		dma_page_write(1, 1, val);
	case 0x8f:
		dma_page_write(1, 0, val);
	case 0x92:
		CPU_A20_LINE((val >> 1) & 1);
		break;
	case 0xa0: case 0xa1:
		pic_write(1, addr, val);
		break;
	case 0xc0: case 0xc2: case 0xc4: case 0xc6: case 0xc8: case 0xca: case 0xcc: case 0xce:
	case 0xd0: case 0xd2: case 0xd4: case 0xd6: case 0xd8: case 0xda: case 0xdc: case 0xde:
		dma_write(1, (addr - 0xc0) >> 1, val);
		break;
	case 0xf7:
		// dummy i/o for BIOS/DOS service
		if(use_service_thread) {
			if(in_service && cursor_moved) {
				// update cursor position before service is done
				pcbios_update_cursor_position();
				cursor_moved = false;
			}
			finish_service_loop();
		}
		break;
	case 0x278: case 0x279: case 0x27a:
		pio_write(1, addr, val);
		break;
	case 0x2e8: case 0x2e9: case 0x2ea: case 0x2eb: case 0x2ec: case 0x2ed: case 0x2ee: case 0x2ef:
		sio_write(3, addr, val);
		break;
	case 0x2f8: case 0x2f9: case 0x2fa: case 0x2fb: case 0x2fc: case 0x2fd: case 0x2fe: case 0x2ff:
		sio_write(1, addr, val);
		break;
	case 0x378: case 0x379: case 0x37a:
		pio_write(0, addr, val);
		break;
	case 0x3b0: case 0x3b2: case 0x3b4: case 0x3b6:
	case 0x3d4:
		crtc_write_addr(val);
		break;
	case 0x3b1: case 0x3b3: case 0x3b5: case 0x3b7:
	case 0x3d5:
		crtc_write_data(val);
		break;
	case 0x3bc: case 0x3bd: case 0x3be:
		pio_write(2, addr, val);
		break;
	case 0x3c0:
		vga_write_attrib(val);
		break;
	case 0x3c2:
		vga_write_ctrl(val);
		break;
	case 0x3c4:
		vga_write_seq_addr(val);
		break;
	case 0x3c5:
		vga_write_seq_data(val);
		break;
	case 0x3c6:
		vga_write_pixel_mask(val);
		break;
	case 0x3c7: case 0x3c8:
		vga_write_dac_addr(addr, val);
		break;
	case 0x3c9:
		vga_write_dac_data(val);
		break;
	case 0x3ce:
		vga_write_gfx_addr(val);
		break;
	case 0x3cf:
		vga_write_gfx_data(val);
		break;
	case 0x3e8: case 0x3e9: case 0x3ea: case 0x3eb: case 0x3ec: case 0x3ed: case 0x3ee: case 0x3ef:
		sio_write(2, addr, val);
		break;
	case 0x3f8: case 0x3f9: case 0x3fa: case 0x3fb: case 0x3fc: case 0x3fd: case 0x3fe: case 0x3ff:
		sio_write(0, addr, val);
		break;
	default:
//		fatalerror("unknown outb %4x,%2x\n", addr, val);
		break;
	}
}

void write_io_word(UINT32 addr, UINT16 val)
{
	check_bp(addr, &out_break_point, 2);
#ifdef ENABLE_DEBUG_IOPORT
	if(skip_debug_ioport++ == 0 && fp_debug_log != NULL) {
		if(!(use_service_thread && addr == 0xf7)) {
			fprintf(fp_debug_log, "outw %04X, %04X\n", addr, val);
		}
	}
#endif
#ifdef SUPPORT_VDD
	if(!vdd_io_write(addr, 2, val))
#endif
	// if the bp hit above now_suspended will be true so it won't hit again in write_io_byte
	{
		write_io_byte(addr + 0, (val >> 0) & 0xff);
		write_io_byte(addr + 1, (val >> 8) & 0xff);
	}
#ifdef ENABLE_DEBUG_IOPORT
	skip_debug_ioport--;
#endif
}

void write_io_dword(UINT32 addr, UINT32 val)
{
	check_bp(addr, &out_break_point, 4);
#ifdef ENABLE_DEBUG_IOPORT
	if(skip_debug_ioport++ == 0 && fp_debug_log != NULL) {
		if(!(use_service_thread && addr == 0xf7)) {
			fprintf(fp_debug_log, "outl %04X, %08X\n", addr, val);
		}
	}
#endif
	// if the bp hit above now_suspended will be true so it won't hit again in write_io_byte/word
	if(addr & 1) {
		write_io_byte(addr + 0, (val >>  0) & 0x00ff);
		write_io_word(addr + 1, (val >>  8) & 0xffff);
		write_io_byte(addr + 3, (val >> 24) & 0x00ff);
	} else {
		write_io_word(addr + 0, (val >>  0) & 0xffff);
		write_io_word(addr + 2, (val >> 16) & 0xffff);
	}
#ifdef ENABLE_DEBUG_IOPORT
	skip_debug_ioport--;
#endif
}

void bop_req(UINT8 *opcode)
{
	switch(opcode[2]) {
	case 0x11:
		// Get Equipment List BOP
		CPU_INC_EIP(3);
		CPU_AX = msdos_get_equipment();
		break;
	case 0x12:
		// Get Memory Size BOP
		CPU_INC_EIP(3);
		CPU_AX = MEMORY_END >> 10;
		break;
	case 0x2b:
		// DOS Loading and Initializing BOP
		CPU_INC_EIP(3 + (UINT32)strlen((const char *)&opcode[3]) + 1);
//		CPU_SET_C_FLAG(1);
//		CPU_AX = 0xffff;
		break;
	case 0x50:
		// DOS Emulation BOP
		CPU_INC_EIP(4);
		dem_req(opcode[3]);
		break;
	case 0x52:
		// XMS BOP
		CPU_INC_EIP(4);
#ifdef SUPPORT_XMS
		xms_req(opcode[3]);
#else
		CPU_AX = 0x0000;
		CPU_BL = 0x80; // function not implemented
#endif
		break;
	case 0x54:
		// Command/Console BOP
		CPU_INC_EIP(4);
		cmd_req(opcode[3]);
		break;
	case 0x55:
		// Set Window Title BOP
		{
			char title[MAX_PATH] = {0};
			const char *src = (const char *)(mem + CPU_DS_BASE + CPU_DX);
			if(CPU_DS != 0 || CPU_DX != 0) {
				int len = 0;
				while(len < MAX_PATH - 1 && src[len] != '\0' && src[len] != '\r' && src[len] != '\n') {
					title[len] = src[len];
					len++;
				}
				title[len] = '\0';
			}
			if(title != '\0') {
				char full_title[MAX_PATH];
				my_snprintf(full_title, sizeof(full_title), "COMMAND.COM - %s", title);
				MySetConsoleTitleA(full_title);
			} else {
				MySetConsoleTitleA("COMMAND.COM");
			}
		}
		CPU_INC_EIP(3);
		break;
	case 0x57:
		// Misc / DOS Utility BOP
		CPU_INC_EIP(4);
		misc_req(opcode[3]);
		break;
	case 0x58:
		// VDD BOP
		CPU_INC_EIP(4);
#ifdef SUPPORT_VDD
		vdd_req(opcode[3]);
#else
		CPU_SET_C_FLAG(1);
		CPU_AX = 0x0001;
#endif
		break;
	case 0x5b:
		// DebugBreak BOP
		CPU_INC_EIP(3);
//		DebugBreak();
		break;
	case 0x60:
		// NTVDM Get Version BOP
		CPU_INC_EIP(3);
		if(win_major_version >= 4) {
			CPU_AX = 0x0400; // Windows NT 4.0 or later
		} else {
			CPU_AX = 0x0300; // Windows NT 3.51 or prior
		}
		break;
	case 0xfe:
		// VDDUnSimulate16 BOP
		CPU_INC_EIP(3);
		msdos_stat |= REQ_UNSIM16;
		break;
	case 0x51:
	case 0x53:
		// Known BOP containing 4 bytes
		unimplemented_bop("BOP %02X %02X (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", opcode[2], opcode[3], CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_INC_EIP(4);
		CPU_AX = 0x0001;
		CPU_SET_C_FLAG(1);
		break;
	default:
		// Unknown BOP, probably 3 bytes
		unimplemented_bop("BOP %02X (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", opcode[2], CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_INC_EIP(3);
		CPU_AX = 0x0001;
		CPU_SET_C_FLAG(1);
		break;
	}
}

void dem_req(UINT8 func)
{
	static char append_dirs[ENV_SIZE] = {0};
	static UINT16 append_state = 0x0000;
	
	switch(func) {
	case 0x00: // DEM Init / Check
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x01: // SUBST: Add Subst Drive (BL = 1:A, 2:B..., DS:DX = path)
		{
			char drv[] = "A:";
			int drive_num = (CPU_BL ? CPU_BL : _getdrive()) - 1;
			if(drive_num >= 0 && drive_num < 26 && !msdos_is_valid_drive(drive_num)) {
				drv[0] = 'A' + drive_num;
				const char *target = msdos_trimmed_path((const char *)(mem + CPU_DS_BASE + CPU_DX), 0, 1);
				if(DefineDosDeviceA(0, drv, target) != 0) {
					msdos_cds_update(drive_num);
					CPU_AX = 0x0000;
					CPU_SET_C_FLAG(0);
				} else {
					CPU_AX = msdos_error_code(GetLastError());
					CPU_SET_C_FLAG(1);
				}
			} else {
				CPU_AX = 0x000f; // invalid drive
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x02: // SUBST: Delete Subst Drive (BL = 1:A, 2:B...)
		{
			char drv[] = "A:";
			int drive_num = (CPU_BL ? CPU_BL : _getdrive()) - 1;
			if(drive_num >= 0 && drive_num < 26 && msdos_is_subst_drive(drive_num)) {
				drv[0] = 'A' + drive_num;
				if(DefineDosDeviceA(DDD_REMOVE_DEFINITION, drv, NULL) != 0) {
					msdos_cds_update(drive_num);
					CPU_AX = 0x0000;
					CPU_SET_C_FLAG(0);
				} else {
					CPU_AX = msdos_error_code(GetLastError());
					CPU_SET_C_FLAG(1);
				}
			} else {
				CPU_AX = 0x000f; // invalid drive
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x03: // SUBST: Query Subst Drive (BL = 1:A, 2:B..., DS:DX = dest buffer)
		{
			char drv[] = "A:", path[MAX_PATH];
			int drive_num = (CPU_BL ? CPU_BL : _getdrive()) - 1;
			if(drive_num >= 0 && drive_num < 26 && msdos_is_subst_drive(drive_num)) {
				drv[0] = 'A' + drive_num;
				if(QueryDosDeviceA(drv, path, MAX_PATH) != 0 && strncmp(path, "\\??\\", 4) == 0) {
					strcpy((char *)(mem + CPU_DS_BASE + CPU_DX), path + 4);
					CPU_AX = 0x0000;
					CPU_SET_C_FLAG(0);
				} else {
					CPU_AX = 0x000f;
					CPU_SET_C_FLAG(1);
				}
			} else {
				CPU_AX = 0x000f; // invalid drive
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x04: // APPEND: Get Append Paths (ES:DI = dest buffer)
		if(append_dirs == '\0') {
			psp_t *psp = (psp_t *)(mem + (current_psp << 4));
			const char *env = msdos_env_get(psp->env_seg, "APPEND");
				if(env != NULL) {
				my_strcpy_s(append_dirs, sizeof(append_dirs), env);
			}
		}
		strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), append_dirs);
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x05: // APPEND: Set Append Paths (DS:SI = src buffer)
		{
			my_strcpy_s(append_dirs, sizeof(append_dirs), (const char *)(mem + CPU_DS_BASE + CPU_SI));
			psp_t *psp = (psp_t *)(mem + (current_psp << 4));
			msdos_env_set(psp->env_seg, "APPEND", append_dirs);
			CPU_AX = 0x0000;
			CPU_SET_C_FLAG(0);
		}
		break;
	case 0x06: // APPEND: Get State
		CPU_BX = append_state;
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x07: // APPEND: Set State
		append_state = CPU_BX;
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x08: // MEM: Get Extended / XMS / UMB Memory Info
		{
			// AX = extended memory KB, DX = UMB free paragraphs
			UINT32 ext_kb = (min(MAX_MEM, 0x4000000) - 0x100000) >> 10;
			CPU_AX = (UINT16)min(ext_kb, 0xffffU);
			CPU_DX = (UINT16)msdos_mem_get_free(UMB_TOP >> 4);
			CPU_SET_C_FLAG(0);
		}
		break;
	default:
		unimplemented_bop("BOP 50 %02X (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", func, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		CPU_AX = 0x0001;
		break;
	}
}

#ifdef SUPPORT_XMS
void xms_req(UINT8 func)
{
	if(!support_xms) {
		CPU_AX = 0x0000;
		CPU_BL = 0x80; // function not implemented
		return;
	}
	try {
		switch(func) {
		case 0x00: msdos_call_xms_00h(); break;
		case 0x01: msdos_call_xms_01h(); break;
		case 0x02: msdos_call_xms_02h(); break;
		case 0x03: msdos_call_xms_03h(); break;
		case 0x04: msdos_call_xms_04h(); break;
		case 0x05: msdos_call_xms_05h(); break;
		case 0x06: msdos_call_xms_06h(); break;
		case 0x07: msdos_call_xms_07h(); break;
		case 0x08: msdos_call_xms_08h(); break;
		case 0x09: msdos_call_xms_09h(); break;
		case 0x0a: msdos_call_xms_0ah(); break;
		case 0x0b: msdos_call_xms_0bh(); break;
		case 0x0c: msdos_call_xms_0ch(); break;
		case 0x0d: msdos_call_xms_0dh(); break;
		case 0x0e: msdos_call_xms_0eh(); break;
		case 0x0f: msdos_call_xms_0fh(); break;
		case 0x10: msdos_call_xms_10h(); break;
		case 0x11: msdos_call_xms_11h(); break;
		case 0x12: msdos_call_xms_12h(); break;
#if defined(HAS_I386)
		case 0x88: msdos_call_xms_88h(); break;
		case 0x89: msdos_call_xms_89h(); break;
		case 0x8e: msdos_call_xms_8eh(); break;
		case 0x8f: msdos_call_xms_8fh(); break;
#endif
		default:
			unimplemented_bop("BOP 52 %02X (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", func, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
			CPU_SET_C_FLAG(1);
			CPU_AX = 0x0001;
			break;
		}
	} catch(...) {
		CPU_AX = 0x0000;
		CPU_BL = 0x8f; // unrecoverable driver error
	}
}
#endif

static char line_input[2048];

DWORD WINAPI msdos_line_input_thread(LPVOID)
{
	int ofs = CPU_DS_BASE_in_service + CPU_DX_in_service;
	int p = 0;
	
	while(1) {
		int chr = msdos_getch(0x21, 0x0a);
		
		if(ctrl_break_pressed || ctrl_c_pressed) {
			p = 0;
			// output ^C
			msdos_putch(0x5e, 0x21, 0x0a);
			msdos_putch(0x43, 0x21, 0x0a);
			msdos_putch(0x0d, 0x21, 0x0a);
			msdos_putch(0x0a, 0x21, 0x0a);
			pcbios_clear_key_buffer();
			msdos_cleanup_pipe_files();
			break;
		} else if(chr == 0x00) {
			// skip 2nd byte
			while((chr = msdos_getch(0x21, 0x0a)) == 0x00) {
			}
		} else if(chr == 0x08) {
			// back space
			if(p > 0) {
				p--;
				if(msdos_ctrl_code_check(line_input[p], 0x21, 0x0a)) {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				} else if(p > 0 && msdos_kanji_2nd_byte_check((UINT8 *)line_input, p)) {
					p--;
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				} else {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				}
			}
		} else if(chr == 0x0d) {
			// carriage return
			break;
		} else if(chr == 0x1b) {
			// escape
			while(p > 0) {
				p--;
				if(msdos_ctrl_code_check(line_input[p], 0x21, 0x0a)) {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				} else {
					msdos_putch(0x08, 0x21, 0x0a);
					msdos_putch(0x20, 0x21, 0x0a);
					msdos_putch(0x08, 0x21, 0x0a);
				}
			}
		} else if(p < sizeof(line_input) - 1) {
			line_input[p++] = chr;
			msdos_putch(chr, 0x21, 0x0a);
		}
	}
	line_input[p] = '\0';
	msdos_putch(0x0d, 0x21, 0x0a);
	msdos_putch(0x0a, 0x21, 0x0a);
	
#if 0
	if(ctrl_break_pressed) {
		ctrl_break_detected = true;
		ctrl_break_pressed = false;
	}
	if(ctrl_c_pressed) {
		ctrl_c_detected = true;
		ctrl_c_pressed = false;
	}
#else
	// only cancel input, don't raise int 23h
	ctrl_break_detected = ctrl_break_pressed = ctrl_c_detected = ctrl_c_pressed = false;
#endif
	service_exit = true;
	return(0);
}

inline void msdos_line_input()
{
#if 0
	// currently this seems to be a little unstable :-(
	if(use_service_thread && !in_service && !in_service_29h &&
	   *(UINT16 *)(mem + 4 * 0x29 + 0) == (IRET_SIZE + 5 * 0x29) &&
	   *(UINT16 *)(mem + 4 * 0x29 + 2) == (IRET_TOP >> 4)) {
		// msdos_putch() will be used in this service
		// if int 29h is hooked, run this service in main thread to call int 29h
		start_service_loop(msdos_line_input_thread);
	} else
#endif
	{
		prepare_service_loop();
		msdos_line_input_thread(NULL);
		cleanup_service_loop();
		REQUEST_HARDWRE_UPDATE();
	}
}

void msdos_format_prompt(UINT16 env_seg, char *dst, size_t dst_size)
{
	const char *fmt = msdos_env_get(env_seg, "PROMPT");
	if(fmt == NULL || *fmt == '\0') {
		fmt = "$P$G";
	}
	size_t out = 0;
	for(const char *ptr = fmt; *ptr != '\0' && out < dst_size - 1; ptr++) {
		if(*ptr == '$' && *(ptr + 1) != '\0') {
			ptr++;
			char c = (*ptr >= 'a' && *ptr <= 'z') ? (*ptr - 'a' + 'A') : *ptr;
			switch(c) {
			case '$':
				dst[out++] = '$';
				break;
			case 'A': // &
				dst[out++] = '&';
				break;
			case 'B': // |
				dst[out++] = '|';
				break;
			case 'C': // (
				dst[out++] = '(';
				break;
			case 'D': // Current date
				{
					SYSTEMTIME st;
					MyGetLocalTime(&st);
					static const char *wday[] = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
					char buf[32];
					my_snprintf(buf, sizeof(buf), "%s %02d/%02d/%04d", wday[st.wDayOfWeek % 7], st.wMonth, st.wDay, st.wYear);
					for(int i = 0; buf[i] != '\0' && out < dst_size - 1; i++) {
						dst[out++] = buf[i];
					}
				}
				break;
			case 'E': // Escape (0x1B)
				dst[out++] = 0x1b;
				break;
			case 'F': // )
				dst[out++] = ')';
				break;
			case 'G': // >
				dst[out++] = '>';
				break;
			case 'H': // Backspace (0x08)
				dst[out++] = 0x08;
				break;
			case 'L': // <
				dst[out++] = '<';
				break;
			case 'N': // Current drive
				dst[out++] = (char)('A' + _getdrive() - 1);
				break;
			case 'P': // Current drive and path
				{
					char path[MAX_PATH];
					if(my_getcwd(path, sizeof(path)) != NULL) {
						my_strcpy_s(path, sizeof(path), msdos_short_path(path));
						for(int i = 0; path[i] != '\0' && out < dst_size - 1; i++) {
							dst[out++] = path[i];
						}
					} else {
						if(out + 3 < dst_size) {
							dst[out++] = (char)('A' + _getdrive() - 1);
							dst[out++] = ':';
							dst[out++] = '\\';
						}
					}
				}
				break;
			case 'Q': // =
				dst[out++] = '=';
				break;
			case 'S': // Space
				dst[out++] = ' ';
				break;
			case 'T': // Current time
				{
					SYSTEMTIME st;
					MyGetLocalTime(&st);
					char buf[32];
					my_snprintf(buf, sizeof(buf), "%2d:%02d:%02d.%02d", st.wHour, st.wMinute, st.wSecond, st.wMilliseconds / 10);
					for(int i = 0; buf[i] != '\0' && out < dst_size - 1; i++) {
						dst[out++] = buf[i];
					}
				}
				break;
			case 'V': // Windows / MS-DOS version
				{
					psp_t *psp = (psp_t *)(mem + (current_psp << 4));
					char buf[64];
					my_snprintf(buf, sizeof(buf), "MS-DOS Version %d.%02d", psp->dos_major_version, psp->dos_minor_version);
					for(int i = 0; buf[i] != '\0' && out < dst_size - 1; i++) {
						dst[out++] = buf[i];
					}
				}
				break;
			case '_': // CR+LF
				if(out + 2 < dst_size) {
					dst[out++] = '\r';
					dst[out++] = '\n';
				}
				break;
			default:
				break;
			}
		} else {
			if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0' && out + 1 < dst_size - 1) {
				dst[out++] = *ptr++;
			}
			dst[out++] = *ptr;
		}
	}
	dst[out] = '\0';
}

char *msdos_split_pipe(char *str)
{
	if(str == NULL) {
		return NULL;
	}
	char *start = str;
	while(*start == ' ' || *start == '\t' || *start == '|') {
		start++;
	}
	if(start != str) {
		memmove(str, start, strlen(start) + 1);
	}
	char *pipe_pos = NULL;
	bool in_quote = false;
	for(char *ptr = str; *ptr != '\0'; ) {
		if(*ptr == '"') {
			in_quote = !in_quote;
			ptr++;
		} else if(!in_quote && *ptr == '|') {
			pipe_pos = ptr;
			break;
		} else if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') {
			ptr += 2;
		} else {
			ptr++;
		}
	}
	char *end = (pipe_pos != NULL) ? pipe_pos : (str + strlen(str));
	while(end > str && (*(end - 1) == ' ' || *(end - 1) == '\t')) {
		end--;
	}
	*end = '\0';
	if(pipe_pos != NULL) {
		char *next = pipe_pos + 1;
		while(*next == ' ' || *next == '\t' || *next == '|') {
			next++;
		}
		if(*next != '\0') {
			return next;
		}
	}
	return NULL;
}

void msdos_cleanup_pipe_files()
{
	if(pipe_in_file[0] != '\0') {
		MySetFileAttributesA(pipe_in_file, FILE_ATTRIBUTE_NORMAL);
		MyDeleteFileA(pipe_in_file);
		pipe_in_file[0] = '\0';
	}
	if(pipe_out_file[0] != '\0') {
		MySetFileAttributesA(pipe_out_file, FILE_ATTRIBUTE_NORMAL);
		MyDeleteFileA(pipe_out_file);
		pipe_out_file[0] = '\0';
	}
	pipe_remain[0] = '\0';
	pipe_aborted = false;
}

void cmd_req_1()
{
	bop_next_cmd_t *DataStruct = (bop_next_cmd_t *)(mem + CPU_DS_BASE + CPU_DX);
	char *CmdLine = (char *)(mem + (DataStruct->CmdLineSeg << 4) + DataStruct->CmdLineOff);
	char *AppName = (char *)(mem + (DataStruct->AppNameSeg << 4) + DataStruct->AppNameOff);
	
	process_t *process = msdos_process_info_get(current_psp);
	psp_t *psp = (psp_t *)(mem + (current_psp << 4));
	mcb_t *mcb_psp = (mcb_t *)(mem + ((current_psp - 1) << 4));
	
	if(DataStruct->EnvBlockSeg == 0) {
		mcb_t *mcb_env = (mcb_t *)(mem + ((psp->env_seg - 1) << 4));
		DataStruct->EnvBlockSeg = psp->env_seg;
		DataStruct->EnvBlockLen = mcb_env->paragraphs * 16;
	} else {
		if(DataStruct->EnvBlockSeg != psp->env_seg) {
			psp->env_seg = DataStruct->EnvBlockSeg;
		}
		mcb_t *mcb_env = (mcb_t *)(mem + ((psp->env_seg - 1) << 4));
		if(mcb_env->mz == 'M' || mcb_env->mz == 'Z') {
			DataStruct->EnvBlockLen = mcb_env->paragraphs * 16;
		}
	}
	DataStruct->CurDrive = _getdrive() - 1;
	DataStruct->NumDrives = 0;
	for(int i = 0; i < 26; i++) {
		if(msdos_is_valid_drive(i)) {
			DataStruct->NumDrives++;
		}
	}
	for(int i = 0; i < 3; i++) {
		if(psp->file_table[i] == 0xff) {
			psp->file_table[i] = i;
		}
	}
	DataStruct->ExitCode = (WORD)(retval & 0xff);
	DataStruct->Unknown1 = 0;
	DataStruct->CodePage = active_code_page;
	
	bool is_command_com = false;
	
	if(process != NULL) {
		if(_stricmp(msdos_file_name(process->module_path), "COMMAND.COM") == 0 || _stricmp(msdos_file_name(process->module_path), "COMMAND") == 0) {
			is_command_com = true;
		}
		if(is_command_com) {
			if(strlen(msdos_default_comspec()) < DataStruct->AppNameLen) {
				strcpy(AppName, msdos_default_comspec());
			} else {
				strcpy(AppName, "COMMAND.COM");
			}
		} else {
			if(strlen(process->module_dir) + 1 + strlen(process->module_path) < DataStruct->AppNameLen) {
				sprintf(AppName, "%s\\%s", process->module_dir, process->module_path);
			} else {
				strcpy(AppName, process->module_path);
			}
		}
	} else {
		strcpy(AppName, mcb_psp->prog_name);
	}
	DataStruct->AppNameLen = (WORD)strlen(AppName) + 1;
	
	static BOOL first = TRUE;
	static BOOL single = FALSE;
	
	if(first) {
		first = FALSE;
		if(!is_command_com || psp->buffer[0] > 0) {
			single = TRUE;
			if(psp->buffer[0] > 0) {
				int len = psp->buffer[0];
				memcpy(CmdLine, psp->buffer + 1, len);
				if(CmdLine[len - 1] != '\n') {
					CmdLine[len++] = '\r';
					CmdLine[len++] = '\n';
				}
				CmdLine[len] = '\0';
			} else {
				strcpy(CmdLine, "\r\n");
			}
			DataStruct->CmdLineLen = (WORD)strlen(CmdLine);
			CPU_SET_C_FLAG(0);
			return;
		}
		// show prologue
		for(int p = 0, ofs = (current_psp << 4) + PSP_SIZE; p < 0x10000; p++, ofs++) {
			if(strncmp((const char *)(mem + ofs), "Microsoft(R) Windows NT DOS", 27) == 0) {
				// Windows NT 4.0
				int len = mem[ofs - 1];
				for(const char* pp = (const char *)(mem + ofs); len; pp++, len--) {
					msdos_putch(*pp, 0x21, 0x0a);
				}
				break;
			} else if(strncmp((const char *)(mem + ofs), "Microsoft(R) Windows DOS", 24) == 0) {
				// Windows 2000, XP
				for(const char* pp = (const char *)(mem + ofs); *pp != '\0'; pp++) {
					msdos_putch(*pp, 0x21, 0x0a);
				}
				break;
			}
		}
	} else if(single) {
		if(is_command_com) {
			msdos_stat |= REQ_EXIT;
		}
		CPU_SET_C_FLAG(1);
		return;
	}
	
	#define MAX_FOR_ITEMS 256
	#define MAX_BATCH_DEPTH 16
	
	#define POP_BATCH() { \
		if(bat_sp >= 0) { \
			if(bat_stack[bat_sp].fp != NULL) { \
				msdos_file_handler_close(bat_stack[bat_sp].fd); \
				fclose(bat_stack[bat_sp].fp); \
				bat_stack[bat_sp].fp = NULL; \
				bat_stack[bat_sp].fd = -1; \
			} \
			if(--bat_sp < 0) { \
				bat_echo = true; \
			} \
		} \
	}
	#define UPDATE_BATCH_ARGS() { \
		int skip = CUR_BAT->shift; \
		int dest = 0; \
		if(skip == 0) { \
			dest = 1; \
		} else { \
			skip--; \
			memset(CUR_BAT->args[0], 0, sizeof(CUR_BAT->args[0])); \
		} \
		for(int i = dest; i <= 9; i++) { \
			memset(CUR_BAT->args[i], 0, sizeof(CUR_BAT->args[i])); \
		} \
		const char *ptr = CUR_BAT->raw_args; \
		while(*ptr != '\0' && dest <= 9) { \
			while(*ptr == ' ' || *ptr == '\t' || *ptr == ',' || *ptr == ';') { \
				ptr++; \
			} \
			if(*ptr == '\0') { \
				break; \
			} \
			char token[MAX_PATH] = {0}; \
			int token_idx = 0; \
			bool in_quote = false; \
			while(*ptr != '\0') { \
				if(*ptr == '"') { \
					in_quote = !in_quote; \
				} else if(!in_quote && (*ptr == ' ' || *ptr == '\t' || *ptr == ',' || *ptr == ';')) { \
					break; \
				} \
				if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') { \
					if(token_idx + 1 < MAX_PATH - 1) { \
						token[token_idx++] = *ptr; \
						token[token_idx++] = *(ptr + 1); \
					} \
					ptr += 2; \
				} else { \
					if(token_idx < MAX_PATH - 1) { \
						token[token_idx++] = *ptr; \
					} \
					ptr++; \
				} \
			} \
			token[token_idx] = '\0'; \
			if(skip > 0) { \
				skip--; \
			} else { \
				my_strcpy_s(CUR_BAT->args[dest++], sizeof(CUR_BAT->args[0]), token); \
			} \
		} \
	}
	#define CUR_BAT (&bat_stack[bat_sp])
	
	typedef struct for_ctx_s {
		bool active;
		char var_char;
		char items[MAX_FOR_ITEMS][MAX_PATH];
		int count;
		int index;
		char do_cmd[MAX_PATH];
		bool suppress;
	} for_ctx_t;
	
	typedef struct bat_ctx_s {
		int fd;
		FILE *fp;
		char args[10][MAX_PATH];
		char raw_args[MAX_PATH];
		int shift;
	} bat_ctx_t;
	
	static for_ctx_t for_ctx = {false};
	static bat_ctx_t bat_stack[MAX_BATCH_DEPTH];
	static int bat_sp = -1;
	static bool bat_echo = true;
	
	#define CREATE_PIPE_TEMP(out_path, created_flag) { \
		(created_flag) = false; \
		if(MyGetTempFileNameA(".", "PIP", 0, (out_path)) != 0) { \
			if(strncmp((out_path), ".\\", 2) == 0) { \
				memmove((out_path), (out_path) + 2, strlen((out_path) + 2) + 1); \
			} \
			(created_flag) = true; \
		} else { \
			char temp_dir[MAX_PATH]; \
			if(GetTempPathA(MAX_PATH, temp_dir) != 0) { \
				my_strcpy_s(temp_dir, sizeof(temp_dir), msdos_short_path(temp_dir)); \
				if(MyGetTempFileNameA(temp_dir, "PIP", 0, (out_path)) != 0) { \
					my_strcpy_s((out_path), MAX_PATH, msdos_short_path((out_path))); \
					(created_flag) = true; \
				} \
			} \
		} \
	}
	#define DELETE_TEMP_FILE(f) { \
		if((f)[0] != '\0') { \
			MySetFileAttributesA((f), FILE_ATTRIBUTE_NORMAL); \
			MyDeleteFileA((f)); \
			(f)[0] = '\0'; \
		} \
	}
	
	while(true) {
		bool suppress = false;
		line_input[0] = '\0';
		
		if(pipe_aborted) {
			msdos_cleanup_pipe_files();
			for_ctx.active = false;
			while(bat_sp >= 0) {
				POP_BATCH();
			}
			continue;
		}
		DELETE_TEMP_FILE(pipe_in_file);
		if(pipe_out_file[0] != '\0') {
			my_strcpy_s(pipe_in_file, sizeof(pipe_in_file), pipe_out_file);
			pipe_out_file[0] = '\0';
		}
		if(pipe_remain[0] != '\0') {
			char cur_stage_cmd[2048];
			my_strcpy_s(cur_stage_cmd, sizeof(cur_stage_cmd), pipe_remain);
			char *next = msdos_split_pipe(cur_stage_cmd);
			if(next != NULL) {
				my_strcpy_s(pipe_remain, sizeof(pipe_remain), next);
				bool temp_created = false;
				CREATE_PIPE_TEMP(pipe_out_file, temp_created);
				if(!temp_created) {
					msdos_cleanup_pipe_files();
					continue;
				}
				my_snprintf(line_input, sizeof(line_input), "%s < %s > %s", cur_stage_cmd, pipe_in_file, pipe_out_file);
			} else {
				pipe_remain[0] = '\0';
				my_snprintf(line_input, sizeof(line_input), "%s < %s", cur_stage_cmd, pipe_in_file);
			}
			goto PARSE_AND_EXEC;
		}
		if(pipe_in_file[0] != '\0' && pipe_remain[0] == '\0') {
			DELETE_TEMP_FILE(pipe_in_file);
		}
		if(for_ctx.active) {
			if(for_ctx.index < for_ctx.count) {
				const char *item = for_ctx.items[for_ctx.index++];
				const char *src = for_ctx.do_cmd;
				int dst_idx = 0;
				for(int i = 0; src[i] != '\0' && dst_idx < MAX_PATH - 1; i++) {
					if(src[i] == '%' && src[i + 1] == for_ctx.var_char) {
						for(int j = 0; item[j] != '\0' && dst_idx < MAX_PATH - 1; j++) {
							line_input[dst_idx++] = item[j];
						}
						i++;
					} else {
						if(msdos_lead_byte_check((UINT8)src[i]) && src[i + 1] != '\0' && dst_idx + 1 < MAX_PATH - 1) {
							line_input[dst_idx++] = src[i++];
						}
						line_input[dst_idx++] = src[i];
					}
				}
				line_input[dst_idx] = '\0';
				suppress = for_ctx.suppress;
				
				if(bat_sp >= 0 && bat_echo && !suppress) {
					char prompt_str[MAX_PATH], prompt[MAX_PATH];
					msdos_format_prompt(psp->env_seg, prompt_str, sizeof(prompt_str));
					my_snprintf(prompt, sizeof(prompt), "\r\n%s%s\r\n", prompt_str, line_input);
					for(const char *ptr = prompt; *ptr != '\0'; ptr++) {
						msdos_putch(*ptr, 0x21, 0x0a);
					}
				}
			} else {
				for_ctx.active = false;
				continue;
			}
		} else if(bat_sp >= 0) {
			// batch file must be interpreted in this BOP
			if(fgets(line_input, sizeof(line_input) - 2, CUR_BAT->fp) == NULL) {
				POP_BATCH();
				continue;
			}
			if(line_input[0] != '\0') {
				int idx = (int)strlen(line_input);
				while(idx > 0 && (line_input[idx - 1] == '\r' || line_input[idx - 1] == '\n')) {
					line_input[--idx] = '\0';
				}
				char* ptr = line_input;
				while(*ptr == ' ' || *ptr == '\t') {
					ptr++;
				}
				if(*ptr == '@') {
					suppress = true;
					ptr++;
					while(*ptr == ' ' || *ptr == '\t') {
						ptr++;
					}
				}
				if(*ptr == '\0' || *ptr == ':') {
					continue;
				}
				// extract %0-%9, %VAR%, %%
				char exp[2048] = {0};
				int exp_idx = 0;
				for(idx = 0; ptr[idx] != '\0' && exp_idx < sizeof(exp) - 1; idx++) {
					if(ptr[idx] == '%') {
						if(ptr[idx + 1] == '%') {
							// %% -> %
							exp[exp_idx++] = '%';
							idx++;
						} else if(ptr[idx + 1] >= '0' && ptr[idx + 1] <= '9') {
							// %0 - %9
							const char *args = CUR_BAT->args[ptr[++idx] - '0'];
							for(int arg_idx = 0; args[arg_idx] != '\0' && exp_idx < sizeof(exp) - 1; arg_idx++) {
								exp[exp_idx++] = args[arg_idx];
							}
						} else {
							// %VAR%
							const char *end = my_strchr(ptr + idx + 1, '%');
							if(end != NULL) {
								int var_len = (int)(end - (ptr + idx + 1));
								if(var_len > 0 && var_len < 128) {
									char var_name[128];
									memcpy(var_name, ptr + idx + 1, var_len);
									var_name[var_len] = '\0';
									const char *val = msdos_env_get(psp->env_seg, var_name);
									if(val != NULL) {
										for(int val_idx = 0; val[val_idx] != '\0' && exp_idx < sizeof(exp) - 1; val_idx++) {
											exp[exp_idx++] = val[val_idx];
										}
									}
								}
								idx += var_len + 1;
							}
						}
					} else {
						if(msdos_lead_byte_check((UINT8)ptr[idx]) && ptr[idx + 1] != '\0' && exp_idx + 1 < sizeof(exp) - 1) {
							exp[exp_idx++] = ptr[idx++];
						}
						exp[exp_idx++] = ptr[idx];
					}
				}
				exp[exp_idx] = '\0';
				my_strcpy_s(line_input, sizeof(line_input), exp);
			}
			if(bat_echo && !suppress) {
				char prompt_str[MAX_PATH], prompt[MAX_PATH];
				msdos_format_prompt(psp->env_seg, prompt_str, sizeof(prompt_str));
				my_snprintf(prompt, sizeof(prompt), "\r\n%s%s\r\n", prompt_str, line_input);
				for(const char* ptr = prompt; *ptr != '\0'; ptr++) {
					msdos_putch(*ptr, 0x21, 0x0a);
				}
			}
		} else {
			msdos_stdio_reopen();
			if(bat_echo) {
				char prompt_str[MAX_PATH], prompt[MAX_PATH];
				msdos_format_prompt(psp->env_seg, prompt_str, sizeof(prompt_str));
				my_snprintf(prompt, sizeof(prompt), "\r\n%s", prompt_str);
				for(const char* ptr = prompt; *ptr != '\0'; ptr++) {
					msdos_putch(*ptr, 0x21, 0x0a);
				}
			}
			msdos_line_input();
		}
		
PARSE_AND_EXEC:
		char *cmd = line_input;
		while(*cmd == ' ' || *cmd == '\t') {
			cmd++;
		}
		int cmd_len = (int)strlen(cmd);
		while(cmd_len > 0 && (cmd[cmd_len - 1] == ' ' || cmd[cmd_len - 1] == '\t')) {
			cmd[--cmd_len] = '\0';
		}
		if(cmd_len == 0) {
			continue;
		}
		if(cmd != line_input) {
			memmove(line_input, cmd, cmd_len + 1);
			cmd = line_input;
		}
		
		// evaluate IF command (supports nested IF):
		// IF [NOT] ERRORLEVEL n command
		// IF [NOT] EXIST file command
		// IF [NOT] string1==string2 command
		bool if_failed = false;
		while(_strnicmp(line_input, "IF", 2) == 0 && (line_input[2] == ' ' || line_input[2] == '\t')) {
			char *ptr = line_input + 2;
			while(*ptr == ' ' || *ptr == '\t') {
				ptr++;
			}
			bool is_not = false;
			if(_strnicmp(ptr, "NOT", 3) == 0 && (ptr[3] == ' ' || ptr[3] == '\t')) {
				is_not = true;
				ptr += 3;
				while(*ptr == ' ' || *ptr == '\t') {
					ptr++;
				}
			}
			bool cond = false;
			if(_strnicmp(ptr, "ERRORLEVEL", 10) == 0 && (ptr[10] == ' ' || ptr[10] == '\t')) {
				ptr += 10;
				while(*ptr == ' ' || *ptr == '\t') {
					ptr++;
				}
				int level = atoi(ptr);
				while(*ptr != '\0' && *ptr != ' ' && *ptr != '\t') {
					ptr++;
				}
				cond = (retval >= level);
			} else if(_strnicmp(ptr, "EXIST", 5) == 0 && (ptr[5] == ' ' || ptr[5] == '\t')) {
				ptr += 5;
				while(*ptr == ' ' || *ptr == '\t') {
					ptr++;
				}
				char path[MAX_PATH] = {0};
				int idx = 0;
				bool in_quote = false;
				while(*ptr != '\0' && idx < MAX_PATH - 1) {
					if(*ptr == '"') {
						in_quote = !in_quote;
					} else if(!in_quote && (*ptr == ' ' || *ptr == '\t')) {
						break;
					}
					if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0' && idx + 1 < MAX_PATH - 1) {
						path[idx++] = *ptr++;
					}
					path[idx++] = *ptr++;
				}
				cond = (my_access(msdos_short_path(msdos_remove_double_quote(path)), 0) == 0);
			} else {
				// string1==string2
				char str1[MAX_PATH] = {0};
				char str2[MAX_PATH] = {0};
				int idx = 0;
				bool in_quote = false;
				while(*ptr != '\0' && idx < MAX_PATH - 1) {
					if(*ptr == '"') {
						in_quote = !in_quote;
					} else if(!in_quote) {
						if(*ptr == ' ' || *ptr == '\t' || (*ptr == '=' && *(ptr + 1) == '=')) {
							break;
						}
					}
					if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0' && idx + 1 < MAX_PATH - 1) {
						str1[idx++] = *ptr++;
					}
					str1[idx++] = *ptr++;
				}
				str1[idx] = '\0';
				while(*ptr == ' ' || *ptr == '\t') {
					ptr++;
				}
				if(*ptr == '=' && *(ptr + 1) == '=') {
					ptr += 2;
					while(*ptr == ' ' || *ptr == '\t') {
						ptr++;
					}
					idx = 0;
					in_quote = false;
					while(*ptr != '\0' && idx < MAX_PATH - 1) {
						if(*ptr == '"') {
							in_quote = !in_quote;
						} else if(!in_quote) {
							if(*ptr == ' ' || *ptr == '\t') {
								break;
							}
						}
						if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0' && idx + 1 < MAX_PATH - 1) {
							str2[idx++] = *ptr++;
						}
						str2[idx++] = *ptr++;
					}
					str2[idx] = '\0';
					cond = (strcmp(str1, str2) == 0);
				}
			}
			if(is_not) {
				cond = !cond;
			}
			if(!cond) {
				if_failed = true;
				break;
			}
			while(*ptr == ' ' || *ptr == '\t') {
				ptr++;
			}
			memmove(line_input, ptr, strlen(ptr) + 1);
		}
		if(if_failed) {
			continue;
		}
		
		// evaluate GOTO <label>
		if(bat_sp >= 0 && _strnicmp(line_input, "GOTO", 4) == 0 && (line_input[4] == ' ' || line_input[4] == '\t')) {
			for_ctx.active = false;
			char *ptr = line_input + 4;
			while(*ptr == ' ' || *ptr == '\t' || *ptr == ':') {
				ptr++;
			}
			char label[128] = {0};
			char *label_ptr = label;
			while(*ptr != '\0' && *ptr != ' ' && *ptr != '\t' && (label_ptr - label) < 127) {
				*label_ptr++ = *ptr++;
				*label_ptr = '\0';
			}
			rewind(CUR_BAT->fp);
			char line[MAX_PATH];
			bool found_label = false;
			while(fgets(line, sizeof(line), CUR_BAT->fp) != NULL) {
				int idx = (int)strlen(line);
				while(idx > 0 && (line[idx - 1] == '\r' || line[idx - 1] == '\n' || line[idx - 1] == ' ' || line[idx - 1] == '\t')) {
					line[--idx] = '\0';
				}
				char *line_ptr = line;
				while(*line_ptr == ' ' || *line_ptr == '\t') {
					line_ptr++;
				}
				if(*line_ptr == ':' && _stricmp(line_ptr + 1, label) == 0) {
					found_label = true;
					break;
				}
			}
			if(!found_label) {
				POP_BATCH();
			}
			continue;
		}
		
		// evaluate FOR %v IN (set) DO command
		if(_strnicmp(line_input, "FOR", 3) == 0 && (line_input[3] == ' ' || line_input[3] == '\t')) {
			char *ptr = line_input + 3;
			while(*ptr == ' ' || *ptr == '\t') {
				ptr++;
			}
			if(*ptr == '%' && *(ptr + 1) != '\0' && (*(ptr + 2) == ' ' || *(ptr + 2) == '\t')) {
				char var_c = *(ptr + 1);
				ptr += 2;
				while(*ptr == ' ' || *ptr == '\t') {
					ptr++;
				}
				if(_strnicmp(ptr, "IN", 2) == 0 && (*(ptr + 2) == ' ' || *(ptr + 2) == '\t' || *(ptr + 2) == '(')) {
					ptr += 2;
					while(*ptr == ' ' || *ptr == '\t') {
						ptr++;
					}
					if(*ptr == '(') {
						ptr++;
						char *close_paren = NULL;
						{
							bool in_quote = false;
							for(char *p = ptr; *p != '\0'; p++) {
								if(*p == '"') {
									in_quote = !in_quote;
								} else if(!in_quote && *p == ')') {
									close_paren = p;
									break;
								} else if(msdos_lead_byte_check((UINT8)*p) && *(p + 1) != '\0') {
									p++;
								}
							}
						}
						if(close_paren != NULL) {
							*close_paren = '\0';
							char *after_paren = close_paren + 1;
							while(*after_paren == ' ' || *after_paren == '\t') {
								after_paren++;
							}
							if(_strnicmp(after_paren, "DO", 2) == 0 && (after_paren[2] == ' ' || after_paren[2] == '\t')) {
								after_paren += 2;
								while(*after_paren == ' ' || *after_paren == '\t') {
									after_paren++;
								}
								for_ctx.active = true;
								for_ctx.var_char = var_c;
								for_ctx.count = 0;
								for_ctx.index = 0;
								for_ctx.suppress = suppress;
								my_strcpy_s(for_ctx.do_cmd, sizeof(for_ctx.do_cmd), after_paren);
								
								const char *p = ptr;
								while(*p != '\0' && for_ctx.count < MAX_FOR_ITEMS) {
									while(*p == ' ' || *p == '\t' || *p == ',' || *p == ';') {
										p++;
									}
									if(*p == '\0') {
										break;
									}
									char token[MAX_PATH] = {0};
									int token_idx = 0;
									bool in_quote = false;
									while(*p != '\0') {
										if(*p == '"') {
											in_quote = !in_quote;
										} else if(!in_quote && (*p == ' ' || *p == '\t' || *p == ',' || *p == ';')) {
											break;
										}
										if(msdos_lead_byte_check((UINT8)*p) && *(p + 1) != '\0') {
											if(token_idx + 1 < MAX_PATH - 1) {
												token[token_idx++] = *p;
												token[token_idx++] = *(p + 1);
											}
											p += 2;
										} else {
											if(token_idx < MAX_PATH - 1) {
												token[token_idx++] = *p;
											}
											p++;
										}
									}
									token[token_idx] = '\0';
									
									const char *unquoted = msdos_remove_double_quote(token);
									if(my_strchr(unquoted, '*') != NULL || my_strchr(unquoted, '?') != NULL) {
										char dir_prefix[MAX_PATH] = {0};
										const char *slash = my_strrchr(unquoted, '\\');
										if(slash == NULL) {
											slash = my_strrchr(unquoted, '/');
										}
										if(slash != NULL) {
											size_t dlen = min((size_t)(slash - unquoted + 1), sizeof(dir_prefix) - 1);
											memcpy(dir_prefix, unquoted, dlen);
											dir_prefix[dlen] = '\0';
										} else if(unquoted[0] != '\0' && unquoted[1] == ':') {
											dir_prefix[0] = unquoted[0];
											dir_prefix[1] = ':';
											dir_prefix[2] = '\0';
										}
										WIN32_FIND_DATAA fd = {0};
										HANDLE hFind = MyFindFirstFileA(unquoted, &fd);
										if(hFind != INVALID_HANDLE_VALUE) {
											do {
												if(!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
													const char *fname = msdos_short_name(&fd);
													my_snprintf(for_ctx.items[for_ctx.count++], MAX_PATH, "%s%s", dir_prefix, fname);
												}
											} while(for_ctx.count < MAX_FOR_ITEMS && MyFindNextFileA(hFind, &fd));
											FindClose(hFind);
										}
									} else {
										my_strcpy_s(for_ctx.items[for_ctx.count++], MAX_PATH, token);
									}
								}
								continue;
							}
						}
					}
				}
			}
		}
		
		// check pipe
		if(pipe_in_file[0] == '\0' && my_strchr(line_input, '|') != NULL) {
			char *next = msdos_split_pipe(line_input);
			cmd = line_input;
			if(next != NULL) {
				bool temp_created = false;
				CREATE_PIPE_TEMP(pipe_out_file, temp_created);
				if(temp_created) {
					my_strcpy_s(pipe_remain, sizeof(pipe_remain), next);
					char temp[2048];
					my_snprintf(temp, sizeof(temp), "%s > %s", cmd, pipe_out_file);
					my_strcpy_s(line_input, sizeof(line_input), temp);
					cmd = line_input;
				} else {
					DELETE_TEMP_FILE(pipe_out_file);
				}
			}
		}
		
		// check CALL command
		bool is_call = false;
		if(_strnicmp(cmd, "CALL", 4) == 0 && (cmd[4] == '\0' || cmd[4] == ' ' || cmd[4] == '\t')) {
			is_call = true;
			cmd += 4;
			while(*cmd == ' ' || *cmd == '\t') {
				cmd++;
			}
			if(*cmd == '\0') {
				continue;
			}
		}
		
		// check EXIT command
		if(_strnicmp(cmd, "EXIT", 4) == 0 && (cmd[4] == '\0' || cmd[4] == ' ' || cmd[4] == '\t')) {
			while(bat_sp >= 0) {
				POP_BATCH();
			}
			msdos_cleanup_pipe_files();
			msdos_stat |= REQ_EXIT;
			CPU_SET_C_FLAG(1);
			return;
		}
		
		// check REM command
		if(_strnicmp(cmd, "REM", 3) == 0 && (cmd[3] == '\0' || cmd[3] == ' ' || cmd[3] == '\t')) {
			continue;
		}
		
		// get command name and args
		char prog[MAX_PATH] = {0};
		char *args = "";
		int prog_len = 0;
		bool in_quote = false;
		
		while(prog_len < MAX_PATH - 1 && cmd[prog_len] != '\0') {
			char c = cmd[prog_len];
			if(c == '"') {
				in_quote = !in_quote;
			} else if(!in_quote) {
				if(c == ' ' || c == '\t' || c == ',' || c == ';' || c == '=' || c == '/' || c == '<' || c == '>' || c == '|') {
					break;
				}
			}
			if(msdos_lead_byte_check((UINT8)c) && cmd[prog_len + 1] != '\0' && prog_len + 1 < MAX_PATH - 1) {
				prog[prog_len] = cmd[prog_len];
				prog_len++;
			}
			prog[prog_len] = cmd[prog_len];
			prog[++prog_len] = '\0';
		}
		if(cmd[prog_len] != '\0') {
			args = cmd + prog_len;
			while(*args == ' ' || *args == '\t') {
				args++;
			}
		}
		
		// check ECHO command
		if(_stricmp(prog, "ECHO") == 0) {
			if(*args == '\0') {
				USHORT lang = get_message_lang();
				const char *msg = NULL;
				if(lang == LANG_FRENCH) {
					msg = bat_echo ? (const char*)echo_on_french : (const char*)echo_off_french;
				} else if(lang == LANG_GERMAN) {
					msg = bat_echo ? (const char*)echo_on_german : (const char*)echo_off_german;
				} else if(lang == LANG_ITALIAN) {
					msg = bat_echo ? (const char*)echo_on_italian : (const char*)echo_off_italian;
				} else if(lang == LANG_DUTCH) {
					msg = bat_echo ? (const char*)echo_on_dutch : (const char*)echo_off_dutch;
				} else if(lang == LANG_DANISH) {
					msg = bat_echo ? (const char*)echo_on_danish : (const char*)echo_off_danish;
				} else if(lang == LANG_SWEDISH) {
					msg = bat_echo ? (const char*)echo_on_swedish : (const char*)echo_off_swedish;
				} else if(lang == LANG_FINNISH) {
					msg = bat_echo ? (const char*)echo_on_finnish : (const char*)echo_off_finnish;
				} else if(lang == LANG_RUSSIAN) {
					msg = bat_echo ? (const char*)echo_on_russian : (const char*)echo_off_russian;
				} else if(lang == LANG_SPANISH) {
					msg = bat_echo ? (const char*)echo_on_spanish : (const char*)echo_off_spanish;
				} else if(lang == LANG_PORTUGUESE) {
					msg = bat_echo ? (const char*)echo_on_portuguese : (const char*)echo_off_portuguese;
				} else if(lang == LANG_BRAZILIAN) {
					msg = bat_echo ? (const char*)echo_on_brazilian : (const char*)echo_off_brazilian;
				} else if(lang == LANG_JAPANESE) {
					msg = bat_echo ? (const char*)echo_on_japanese : (const char*)echo_off_japanese;
				} else if(lang == LANG_KOREAN) {
					msg = bat_echo ? (const char*)echo_on_korean : (const char*)echo_off_korean;
				} else if(lang == LANG_CHINESE) {
					msg = bat_echo ? (const char*)echo_on_chinese : (const char*)echo_off_chinese;
				} else if(lang == LANG_TAIWANESE) {
					msg = bat_echo ? (const char*)echo_on_taiwanese : (const char*)echo_off_taiwanese;
				} else if(lang == LANG_TAIWANESE_IBM5550) {
					msg = taiwanese_from_big5_to_ibm5550(bat_echo ? (const char*)echo_on_taiwanese : (const char*)echo_off_taiwanese);
				} else {
					msg = bat_echo ? "ECHO is on\r\n" : "ECHO is off\r\n";
				}
				for(const char *ptr = msg; *ptr != '\0'; ptr++) {
					msdos_putch(*ptr, 0x21, 0x0a);
				}
				continue;
			} else if(_stricmp(args, "OFF") == 0) {
				bat_echo = false;
				continue;
			} else if(_stricmp(args, "ON") == 0) {
				bat_echo = true;
				continue;
			}
		}
		
		// check SHIFT command
		if(_stricmp(prog, "SHIFT") == 0) {
			if(bat_sp >= 0) {
				CUR_BAT->shift++;
				UPDATE_BATCH_ARGS();
			}
			continue;
		}
		
		// check if this is internal command
		bool is_drive_change = (prog_len == 2 && prog[1] == ':' && args[0] == '\0');
		bool is_internal = is_drive_change || (cmd[0] == '/');
		
		if(!is_internal) {
			static const char *cmds = ";CD;CHDIR;COPY;DEL;ERASE;DIR;MD;MKDIR;RD;RMDIR;REN;RENAME;TYPE;VERIFY;BREAK;CHCP;CLS;CTTY;DATE;EXIT;LFNFOR;LH;LOADHIGH;LOCK;UNLOCK;PATH;PROMPT;SET;TIME;TRUENAME;VER;VOL;CALL;ECHO;FOR;GOTO;IF;PAUSE;REM;";
			char tmp[MAX_PATH];
			my_snprintf(tmp, sizeof(tmp), ";%s;", prog);
			is_internal = (my_strcasestr(cmds, tmp) != NULL);
		}
		if(!is_internal && prog_len > 0) {
			// search and execute bat/com/exe file
			char path[MAX_PATH] = {0};
			if(msdos_search_command_file(prog, psp->env_seg, path, false)) {
				if(check_file_extension(path, ".BAT")) {
					if(!is_call) {
						POP_BATCH();
					}
					if(bat_sp + 1 < MAX_BATCH_DEPTH) {
						int fd = msdos_open(msdos_short_path(path), _O_RDONLY, 0x00);
						if(fd != -1) {
							FILE *fp = _fdopen(fd, "r");
							if(fp != NULL) {
								if(++bat_sp == 0) {
									bat_echo = true;
								}
								CUR_BAT->fd = fd;
								CUR_BAT->fp = fp;
								CUR_BAT->shift = 0;
								my_strcpy_s(CUR_BAT->raw_args, sizeof(CUR_BAT->raw_args), args);
								memset(CUR_BAT->args, 0, sizeof(CUR_BAT->args));
								my_strcpy_s(CUR_BAT->args[0], sizeof(CUR_BAT->args[0]), prog);
								UPDATE_BATCH_ARGS();
							} else {
								msdos_file_handler_close(fd);
								_close(fd);
							}
						}
					} else {
						const char *msg = "Too many nested batch files\r\n";
						for(const char *ptr = msg; *ptr != '\0'; ptr++) {
							msdos_putch(*ptr, 0x21, 0x0a);
						}
					}
					continue;
				} else {
					// check pipe
					char pipe_stdin_path[MAX_PATH] = {0};
					char pipe_stdout_path[MAX_PATH] = {0};
					char pipe_stderr_path[MAX_PATH] = {0};
					bool append_stdout = false;
					bool append_stderr = false;
					char argv[2][MAX_PATH];
					int argc = 0;
					char tmp[MAX_PATH], *token;
					
					if(args[0] != '\0' && (my_strchr(args, '>') != NULL || my_strchr(args, '<') != NULL || my_strchr(args, '|') != NULL)) {
						#define GET_FILE_PATH() { \
							if(*token != '>' && *token != '<') { \
								token++; \
							} \
							token++; \
							if(*token == '>') { \
								token++; \
							} \
							while(*token == ' ' || *token == '\t') { \
								token++; \
							} \
							char *ptr = token; \
							bool in_quote = false; \
							while(*ptr != '\r' && *ptr != '\0') { \
								if(*ptr == '"') { \
									in_quote = !in_quote; \
								} else if(!in_quote && (*ptr == ' ' || *ptr == '\t' || *ptr == '<' || *ptr == '>' || *ptr == '|')) { \
									break; \
								} \
								if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') { \
									ptr += 2; \
								} else { \
									ptr++; \
								} \
							} \
							*ptr = '\0'; \
						}
						
						my_strcpy_s(tmp, sizeof(tmp), args);
						
						if((token = msdos_find_redir_op(args, "0<")) != NULL || (token = msdos_find_redir_op(args, "<")) != NULL) {
							GET_FILE_PATH();
							my_strcpy_s(pipe_stdin_path, sizeof(pipe_stdin_path), msdos_remove_double_quote(token));
							my_strcpy_s(args, sizeof(line_input) - (args - line_input), tmp);
						}
						if((token = msdos_find_redir_op(args, "1>")) != NULL || (token = msdos_find_redir_op(args, ">")) != NULL) {
							append_stdout = (strncmp(token,  "1>>", 3) == 0 || strncmp(token,  ">>", 2) == 0);
							GET_FILE_PATH();
							my_strcpy_s(pipe_stdout_path, sizeof(pipe_stdout_path), msdos_remove_double_quote(token));
							my_strcpy_s(args, sizeof(line_input) - (args - line_input), tmp);
						}
						if((token = msdos_find_redir_op(args, "2>")) != NULL) {
							append_stderr = (strncmp(token,  "2>>", 3) == 0);
							GET_FILE_PATH();
							my_strcpy_s(pipe_stderr_path, sizeof(pipe_stderr_path), msdos_remove_double_quote(token));
							my_strcpy_s(args, sizeof(line_input) - (args - line_input), tmp);
						}
						#undef GET_FILE_PATH
						
						bool in_quote = false;
						
						for(char *ptr = args; *ptr != '\0'; ) {
							if(*ptr == '"') {
								in_quote = !in_quote;
								ptr++;
							} else if(!in_quote) {
								if(*ptr == '<' || *ptr == '>' || *ptr == '|') {
									*ptr = '\0';
									break;
								}
								if((*ptr == '0' && *(ptr + 1) == '<') || ((*ptr == '1' || *ptr == '2') && *(ptr + 1) == '>')) {
									if(ptr == args || *(ptr - 1) == ' ' || *(ptr - 1) == '\t') {
										*ptr = '\0';
										break;
									}
								}
								if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') {
									ptr += 2;
								} else {
									ptr++;
								}
							} else if(msdos_lead_byte_check((UINT8)*ptr) && *(ptr + 1) != '\0') {
								ptr += 2;
							} else {
								ptr++;
							}
						}
						int args_len = (int)strlen(args);
						while(args_len > 0 && (args[args_len - 1] == ' ' || args[args_len - 1] == '\t')) {
							args[--args_len] = '\0';
						}
					}
					
					// check if specified proram is Win32 program
					bool is_win32_pe = false;
					bool is_win32_cui = false;
					{
						int fd = my_open(path, _O_RDONLY | _O_BINARY);
						if(fd != -1) {
							memset(file_buffer, 0, sizeof(file_buffer));
							size_t length = _read(fd, file_buffer, sizeof(file_buffer));
							_close(fd);
							msdos_is_dos_program(file_buffer, length, &is_win32_pe, &is_win32_cui);
						}
					}
					if(is_win32_pe) {
						char win32_cmd[2048];
						if(args[0] != '\0') {
							my_snprintf(win32_cmd, sizeof(win32_cmd), "\"%s\" %s", path, args);
						} else {
							my_snprintf(win32_cmd, sizeof(win32_cmd), "\"%s\"", path);
						}
#ifdef ENABLE_DEBUG_OPEN_FILE
						if(fp_debug_log != NULL) {
							fprintf(fp_debug_log, "win32_exec(%s)\n", win32_cmd);
						}
#endif
						retval = win32_exec(win32_cmd, is_win32_cui, pipe_stdin_path, pipe_stdout_path, append_stdout, pipe_stderr_path, append_stderr);
						DataStruct->ExitCode = (WORD)(retval & 0xff);
						msdos_sda_update(current_psp);
						continue;
					}
					
					// start
					param_block_t *param = (param_block_t *)(mem + WORK_TOP);
					if(DataStruct->EnvBlockSeg != 0) {
						psp->env_seg = DataStruct->EnvBlockSeg;
						param->env_seg = DataStruct->EnvBlockSeg;
					} else {
						param->env_seg = psp->env_seg;
					}
					param->cmd_line.w.l = 56;
					param->cmd_line.w.h = (WORK_TOP >> 4);
					param->fcb1.w.l = 24;
					param->fcb1.w.h = (WORK_TOP >> 4);
					param->fcb2.w.l = 40;
					param->fcb2.w.h = (WORK_TOP >> 4);
					
					if(args[0] != '\0') {
						my_strcpy_s(tmp, sizeof(tmp), args);
						token = my_strtok(tmp, " ");
						for(; token && argc < 2;) {
							if(strlen(token) != 0) {
								my_strcpy_s(argv[argc++], sizeof(argv[0]), token);
							}
							token = my_strtok(NULL, " ");
						}
						my_snprintf(tmp, sizeof(tmp), " %s", args);
					} else {
						tmp[0] = '\0';
					}
					for(int i = 0, tmp_ofs = 24; i < 2; i++, tmp_ofs += 16) {
						fcb_t *fcb = (fcb_t *)(mem + WORK_TOP + tmp_ofs);
						if(i < argc) {
							msdos_init_fcb_in_psp(fcb, argv[i]);
						} else {
							msdos_init_fcb_in_psp(fcb, NULL);
						}
					}
					cmd_line_t *cmd_line = (cmd_line_t *)(mem + WORK_TOP + 56);
					cmd_line->len = (UINT8)strlen(tmp);
					my_strcpy_s(cmd_line->cmd, sizeof(cmd_line->cmd), tmp);
					cmd_line->cmd[cmd_line->len] = 0x0d;
					
					try {
						if(msdos_process_exec(msdos_short_path(path), param, 0)) {
							CPU_AX = 0x0002;
							CPU_SET_C_FLAG(1);
						} else {
							CPU_AX = 0x0000;
							CPU_SET_C_FLAG(0);
						}
					} catch(...) {
						CPU_AX = 0x0002;
						CPU_SET_C_FLAG(1);
					}
					
					// open pipe
					if(!CPU_C_FLAG) {
						psp = (psp_t *)(mem + (current_psp << 4));
						int fd = -1;
						int sio_port = 0;
						int lpt_port = 0;
						
						if(pipe_stdin_path[0] != '\0') {
							if(msdos_is_device_path(pipe_stdin_path)) {
								fd = msdos_open_device(pipe_stdin_path, _O_RDONLY | _O_BINARY, &sio_port, &lpt_port);
							} else {
								fd = my_open(pipe_stdin_path, _O_RDONLY | _O_BINARY);
							}
							if(fd != -1) {
								msdos_file_handler_open(fd, pipe_stdin_path, _isatty(fd), 0, msdos_device_info(pipe_stdin_path), current_psp, sio_port, lpt_port);
								psp->file_table[0] = fd;
								msdos_psp_set_file_table(fd, fd, current_psp);
							}
						}
						if(pipe_stdout_path[0] != '\0') {
							if(!append_stdout && my_access(pipe_stdout_path, 0) == 0) {
								MySetFileAttributesA(pipe_stdout_path, FILE_ATTRIBUTE_NORMAL);
								MyDeleteFileA(pipe_stdout_path);
							}
							if(msdos_is_device_path(pipe_stdout_path)) {
								fd = msdos_open_device(pipe_stdout_path, _O_WRONLY | _O_BINARY, &sio_port, &lpt_port);
							} else if(append_stdout) {
								fd = my_open(pipe_stdout_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_APPEND, _S_IREAD | _S_IWRITE);
							} else {
								fd = my_open(pipe_stdout_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE);
							}
							if(fd != -1) {
								msdos_file_handler_open(fd, pipe_stdout_path, _isatty(fd), 1, msdos_device_info(pipe_stdout_path), current_psp, sio_port, lpt_port);
								psp->file_table[1] = fd;
								msdos_psp_set_file_table(fd, fd, current_psp);
							}
						}
						if(pipe_stderr_path[0] != '\0') {
							if(!append_stderr && my_access(pipe_stderr_path, 0) == 0) {
								MySetFileAttributesA(pipe_stderr_path, FILE_ATTRIBUTE_NORMAL);
								MyDeleteFileA(pipe_stderr_path);
							}
							if(msdos_is_device_path(pipe_stderr_path)) {
								fd = msdos_open_device(pipe_stderr_path, _O_WRONLY | _O_BINARY, &sio_port, &lpt_port);
							} else if(append_stderr) {
								fd = my_open(pipe_stderr_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_APPEND, _S_IREAD | _S_IWRITE);
							} else {
								fd = my_open(pipe_stderr_path, _O_WRONLY | _O_BINARY | _O_CREAT | _O_TRUNC, _S_IREAD | _S_IWRITE);
							}
							if(fd != -1) {
								msdos_file_handler_open(fd, pipe_stderr_path, _isatty(fd), 1, msdos_device_info(pipe_stderr_path), current_psp, sio_port, lpt_port);
								psp->file_table[2] = fd;
								msdos_psp_set_file_table(fd, fd, current_psp);
							}
						}
					}
					return;
				}
			}
			// show error message
			USHORT lang = get_message_lang();
			const char *msg = NULL;
			if(lang == LANG_FRENCH) {
				msg = (const char*)bad_command_french;
			} else if(lang == LANG_GERMAN) {
				msg = (const char*)bad_command_german;
			} else if(lang == LANG_ITALIAN) {
				msg = (const char*)bad_command_italian;
			} else if(lang == LANG_DUTCH) {
				msg = (const char*)bad_command_dutch;
			} else if(lang == LANG_DANISH) {
				msg = (const char*)bad_command_danish;
			} else if(lang == LANG_SWEDISH) {
				msg = (const char*)bad_command_swedish;
			} else if(lang == LANG_FINNISH) {
				msg = (const char*)bad_command_finnish;
			} else if(lang == LANG_RUSSIAN) {
				msg = (const char*)bad_command_russian;
			} else if(lang == LANG_SPANISH) {
				msg = (const char*)bad_command_spanish;
			} else if(lang == LANG_PORTUGUESE) {
				msg = (const char*)bad_command_portuguese;
			} else if(lang == LANG_BRAZILIAN) {
				msg = (const char*)bad_command_brazilian;
			} else if(lang == LANG_JAPANESE) {
				msg = (const char*)bad_command_japanese;
			} else if(lang == LANG_KOREAN) {
				msg = (const char*)bad_command_korean;
			} else if(lang == LANG_CHINESE) {
				msg = (const char*)bad_command_chinese;
			} else if(lang == LANG_TAIWANESE) {
				msg = (const char*)bad_command_taiwanese;
			} else if(lang == LANG_TAIWANESE_IBM5550) {
				msg = taiwanese_from_big5_to_ibm5550((const char*)bad_command_taiwanese);
			} else {
				msg = "Bad Command or file name\r\n";
			}
			for(const char* ptr = msg; *ptr != '\0'; ptr++) {
				msdos_putch(*ptr, 0x21, 0x0a);
			}
			continue;
		}
		
		// internal command will be executed by command.com
		if(cmd[0] == '/' && (cmd[1] == 'c' || cmd[1] == 'C' || cmd[1] == 'k' || cmd[1] == 'K')) {
			my_snprintf(CmdLine, 256, "%s\r\n", cmd);
		} else {
			my_snprintf(CmdLine, 256, "/C %s\r\n", cmd);
		}
		DataStruct->CmdLineLen = (WORD)strlen(CmdLine);
		CPU_SET_C_FLAG(0);
		return;
	}
}

void cmd_req(UINT8 func)
{
	switch(func) {
	case 0x00: // Kill the VDM
		msdos_stat |= REQ_EXIT;
		break;
	case 0x01: // Get New App to Start
		cmd_req_1();
		break;
	case 0x02: // Get COMSPEC
		strcpy((char *)(mem + CPU_DS_BASE + CPU_DX), msdos_default_comspec());
		CPU_AX = (UINT16)strlen(msdos_default_comspec());
		CPU_SET_C_FLAG(0);
		break;
	case 0x03: // Save World
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x04: // Restore World
		{
			// current drive may be changed by executed 32bit command
			int cur_drv = _getdrive() - 1;
			if(cur_drv >= 0 && cur_drv < 26) {
				msdos_cds_update(cur_drv);
			}
			msdos_sda_update(current_psp);
			CPU_AX = 0x0000;
			CPU_SET_C_FLAG(0);
		}
		break;
	case 0x05: // Sync Environment
		{
			psp_t *psp = (psp_t *)(mem + (current_psp << 4));
			if(CPU_ES != 0) {
				psp->env_seg = CPU_ES;
			}
			mcb_t *mcb_env = (mcb_t *)(mem + ((psp->env_seg - 1) << 4));
			CPU_LOAD_SREG(CPU_ES_INDEX, psp->env_seg);
			CPU_CX = (mcb_env->mz == 'M' || mcb_env->mz == 'Z') ? (mcb_env->paragraphs * 16) : env_size;
			CPU_AX = 0x0000;
			CPU_SET_C_FLAG(0);
		}
		break;
	case 0x06: // Init Console / Standard Handles
		{
			psp_t *psp = (psp_t *)(mem + (current_psp << 4));
			for(int i = 0; i < 3; i++) {
				if(psp->file_table[i] == 0xff) {
					psp->file_table[i] = i;
				}
			}
		}
		break;
	case 0x07: // Check Binary Format
	case 0x0f: // Check Binary Format Ex
		{
			const char *path = (const char *)(mem + CPU_DS_BASE + CPU_DX);
			if(my_access(path, 0) != 0) {
				CPU_AX = ERROR_FILE_NOT_FOUND;
				CPU_SET_C_FLAG(1);
			} else if(check_file_extension(path, ".COM") || check_file_extension(path, ".EXE")) {
				bool is_dos = false;
				int fd = my_open(path, _O_RDONLY | _O_BINARY);
				if(fd != -1) {
					memset(file_buffer, 0, sizeof(file_buffer));
					size_t length = _read(fd, file_buffer, sizeof(file_buffer));
					_close(fd);
					is_dos = msdos_is_dos_program(file_buffer, length);
				}
				if(is_dos) {
					CPU_AX = 0x0000;
					CPU_SET_C_FLAG(0);
				} else {
					CPU_AX = 0x00c1; // bad exec format
					CPU_SET_C_FLAG(1);
				}
			} else {
				CPU_AX = 0x00c1; // bad exec format
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x08: // Start External Command
		{
			int ret;
			char command[MAX_PATH];
			my_snprintf(command, sizeof(command), "cmd.exe /c %s", (const char *)(mem + CPU_DS_BASE + CPU_SI));
			while(strlen(command) > 0 && (command[strlen(command) - 1] == '\r' || command[strlen(command) - 1] == '\n')) {
				command[strlen(command) - 1] = '\0';
			}
			if((ret = system(command)) == -1) {
				CPU_AL = 0x02; // file not found
			} else {
				CPU_AL = ret;
			}
			CPU_SET_C_FLAG(0);
		}
		break;
	case 0x09: // Get Init Info
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x0a: // Start Default 32-bit Command Interpreter
		{
			int ret;
			if((ret = system("cmd.exe")) == -1) {
				CPU_AL = 0x02; // file not found
			} else {
				CPU_AL = ret;
			}
			CPU_SET_C_FLAG(0);
		}
		break;
	case 0x0b: // Set Exit Code
		retval = CPU_DX;
		msdos_sda_update(current_psp);
		CPU_SET_C_FLAG(0);
		break;
	case 0x0c: // Get Standard Handle Info
		{
			msdos_stdio_reopen();
			process_t *process = msdos_process_info_get(current_psp);
			UINT16 info = 0;
			// bit 0: STDIN redirected, bit 1: STDOUT redirected, bit 2: STDERR redirected
			for(int i = 0; i < 3; i++) {
				int fd = msdos_psp_get_file_table(i, current_psp);
				if(fd < process->max_files && file_handler[fd].valid && !file_handler[fd].atty) {
					info |= (1 << i);
				}
			}
			CPU_AX = info;
			CPU_SET_C_FLAG(0);
		}
		break;
	case 0x0d: // Reinit Console
		msdos_stdio_reopen();
		if(is_win2k_or_later && (dwConsoleMode & (ENABLE_INSERT_MODE | ENABLE_QUICK_EDIT_MODE))) {
			SetConsoleMode(hConIn, dwConsoleMode | ENABLE_EXTENDED_FLAGS);
		} else {
			SetConsoleMode(hConIn, dwConsoleMode);
		}
		active_code_page = get_input_code_page();
		msdos_nls_tables_update();
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x0e: // Get Startup / Autoexec Command Info
		CPU_AX = 0x0000;
		CPU_DX = 0x0000; // no additional commands that should be started in start-up
		CPU_SET_C_FLAG(0);
		break;
	case 0x10: // Get Start Information
		CPU_AL = 0x00; // started from an existing console
		break;
	case 0x11: // Set Current Drive
		if(CPU_DL < 26 && _chdrive(CPU_DL + 1) == 0) {
			msdos_cds_update(CPU_DL);
			msdos_sda_update(current_psp);
			CPU_AX = 0x0000;
			CPU_SET_C_FLAG(0);
		} else {
			CPU_AX = 0x000f; // invalid drive
			CPU_SET_C_FLAG(1);
		}
		break;
	case 0x12: // Get Current Drive
		CPU_AL = (UINT8)(_getdrive() - 1);
		CPU_SET_C_FLAG(0);
		break;
	case 0x13: // Set Current Directory
		{
			const char *path = msdos_trimmed_path((char *)(mem + CPU_DS_BASE + CPU_DX), 0, 1);
			if(my_chdir(path) == 0) {
				int drv = msdos_drive_number(path);
				msdos_cds_update(drv);
				msdos_sda_update(current_psp);
				CPU_AX = 0x0000;
				CPU_SET_C_FLAG(0);
			} else {
				CPU_AX = 0x0003; // path not found
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x14: // Get Current Directory
		{
			char path[MAX_PATH];
			if(CPU_DL < 26 && my_getdcwd(CPU_DL + 1, path, MAX_PATH) != NULL) {
				my_strcpy_s(path, sizeof(path), msdos_short_path(path));
				if(path[1] == ':') {
					strcpy((char *)(mem + CPU_DS_BASE + CPU_SI), path + 3);
				} else {
					strcpy((char *)(mem + CPU_DS_BASE + CPU_SI), path);
				}
				CPU_AX = 0x0000;
				CPU_SET_C_FLAG(0);
			} else {
				CPU_AX = 0x000f; // invalid drive
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	default:
		unimplemented_bop("BOP 54 %02X (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", func, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		CPU_AX = 0x0001;
		break;
	}
}

void misc_req(UINT8 func)
{
	switch(func) {
	case 0x00: // Misc Init / Version Check
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x01: // Debug / Trace Hook Notification
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	case 0x02: // Query Memory Configuration
		{
			CPU_AX = (UINT16)(MEMORY_END >> 10);
			UINT32 ext_kb = (min(MAX_MEM, 0x4000000) - 0x100000) >> 10;
			CPU_DX = (UINT16)min(ext_kb, 0xffffU);
			CPU_SET_C_FLAG(0);
		}
		break;
	case 0x03: // Get Environment Variable
		{
			psp_t *psp = (psp_t *)(mem + (current_psp << 4));
			const char *name = (const char *)(mem + CPU_DS_BASE + CPU_SI);
			const char *val = msdos_env_get(psp->env_seg, name);
			if(val != NULL) {
				strcpy((char *)(mem + CPU_ES_BASE + CPU_DI), val);
				CPU_AX = (UINT16)strlen(val);
				CPU_SET_C_FLAG(0);
			} else {
				*(char *)(mem + CPU_ES_BASE + CPU_DI) = '\0';
				CPU_AX = 0x0000;
				CPU_SET_C_FLAG(1);
			}
		}
		break;
	case 0x04: // Flush Console / Sync I/O
		if(use_vram_thread) {
			vram_flush();
		}
		CPU_AX = 0x0000;
		CPU_SET_C_FLAG(0);
		break;
	default:
		unimplemented_bop("BOP 57 %02X (AX=%04X BX=%04X CX=%04X DX=%04X SI=%04X DI=%04X DS=%04X ES=%04X)\n", func, CPU_AX, CPU_BX, CPU_CX, CPU_DX, CPU_SI, CPU_DI, CPU_DS, CPU_ES);
		CPU_SET_C_FLAG(1);
		CPU_AX = 0x0001;
		break;
	}
}

#ifdef SUPPORT_VDD
void vdd_init()
{
/*
	memset(vdd_modules, 0, sizeof(vdd_modules));
	memset(vdd_io, 0, sizeof(vdd_io));
	memset(vdd_irq_owner, 0, sizeof(vdd_irq_owner));
	vdd_mem = NULL;
	hNTVDM = NULL;
*/
}

void vdd_finish()
{
	if (hNTVDM) {
		if (vdd_mem) {
			for (DWORD page = 0; page < MAX_MEM_PAGE; page++) {
				if ((vdd_mem + page)->mem) {
					VirtualFree((vdd_mem + page)->mem, 0, MEM_RELEASE);
					(vdd_mem + page)->mem = NULL;
				}
				(vdd_mem + page)->hvdd = NULL;
			}
			free(vdd_mem);
			vdd_mem = NULL;
		}
		for (int i = 0; i < 5; i++) {
			if (vdd_io[i].io_range) {
				HeapFree(GetProcessHeap(), 0, vdd_io[i].io_range);
				vdd_io[i].io_range = NULL;
			}
			vdd_io[i].hvdd = NULL;
		}
		for (int i = 0; i < 16; i++) {
			vdd_irq_owner[i] = NULL;
		}
		for (int i = 0; i < 5; i++) {
			if (vdd_modules[i].hvdd) {
				FreeLibrary(vdd_modules[i].hvdd);
				vdd_modules[i].hvdd = NULL;
			}
		}
		FreeLibrary(hNTVDM);
		hNTVDM = NULL;
	}
}

void vdd_req(char func)
{
	/*
	 * RegisterModule
	 * DS:SI DLL
	 * ES:DI init func name
	 * DS:BX dispatch routine name
	 */
	if (func == 0x00) {
		if (!hNTVDM) {
			// preload ntvdm.exe
			typedef void (WINAPI* SetFuncTableFunction)(PVDD_FUNC_TABLE ptr);
			SetFuncTableFunction pfnSetFuncTable = NULL;
			if ((hNTVDM = LoadLibraryA("ntvdm.exe")) != NULL) {
				pfnSetFuncTable = reinterpret_cast<SetFuncTableFunction>(::GetProcAddress(hNTVDM, "SetFuncTable"));
			}
			if (!pfnSetFuncTable) {
				if (hNTVDM) {
					FreeLibrary(hNTVDM);
					hNTVDM = NULL;
				}
				CPU_SET_C_FLAG(1);
				CPU_AX = GetLastError();
				return;
			}
			VDD_FUNC_TABLE func_table;
			vdd_init_table(&func_table);
			pfnSetFuncTable(&func_table);
		}
		LPCSTR dll = (LPCSTR)(mem + CPU_DS_BASE + CPU_SI);
		LPCSTR init = (LPCSTR)(mem + CPU_ES_BASE + CPU_DI);
		LPCSTR dispatch = (LPCSTR)(mem + CPU_DS_BASE + CPU_BX);
		HMODULE hVdd = LoadLibraryA(dll);
		if (!hVdd) {
			CPU_SET_C_FLAG(1);
			CPU_AX = 0x0001; //GetLastError();
			return;
		}
		FARPROC pfnInit = GetProcAddress(hVdd, init);
		FARPROC pfnDispatch = GetProcAddress(hVdd, dispatch);
		if (!pfnDispatch) {
			FreeLibrary(hVdd);
			CPU_SET_C_FLAG(1);
			CPU_AX = 0x0002;
			return;
		}
#if 0
		// FIXME: not sure if init==NULL should be allowed
		if (!pfnInit) {
			FreeLibrary(hVdd);
			CPU_SET_C_FLAG(1);
			CPU_AX = 0x0003;
			return;
		}
#endif
		int i;
		// Try to locate the handle in case it was already added to the list during DLL initialisation
		for (i = 0; i < 5; i++) {
			if (vdd_modules[i].hvdd == hVdd) {
				vdd_modules[i].dispatch = pfnDispatch;
				break;
			}
		}
		// If not found, try to add it
		if (i == 5) {
			for (i = 0; i < 5; i++) {
				if (!vdd_modules[i].hvdd) {
					vdd_modules[i].hvdd = hVdd;
					vdd_modules[i].dispatch = pfnDispatch;
					break;
				}
			}
		}
		if (i == 5) {
			FreeLibrary(hVdd);
			CPU_SET_C_FLAG(1);
			CPU_AX = 0x0004;
			return;
		}
		CPU_SET_C_FLAG(0);
		CPU_AX = i + 1;
		if (pfnInit) {
			pIntelRegister = (X86_CONTEXT*)(((ULONG_PTR)bytIntelRegister + 15) & ~15);
			vdd_store_intel_register();
#if defined(_MSC_VER) || (defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 7)))
			__try {
				pfnInit();
			} __except(EXCEPTION_EXECUTE_HANDLER) {
				pIntelRegister->EFlags |= 0x1; // CF = 1
				pIntelRegister->Eax |= 0xffff; // AX = FFFFh
			}
#else
			pfnInit();
#endif
			vdd_restore_intel_register();
		}
	}
	/* UnregisterModule */
	else if (func == 0x01) {
		WORD handle = CPU_AX - 1;
		if ((handle >= 5) || !vdd_modules[handle].hvdd) {
			return; // ntvdm exits here
		}
		for (int i = 0; i < 5; i++) {
			if (vdd_io[i].hvdd == vdd_modules[handle].hvdd) {
				if (vdd_io[i].io_range) {
					HeapFree(GetProcessHeap(), 0, vdd_io[i].io_range);
					vdd_io[i].io_range = NULL;
				}
				vdd_io[i].hvdd = NULL;
			}
		}
		for (int i = 0; i < 16; i++) {
			if (vdd_irq_owner[i] == vdd_modules[handle].hvdd) {
				vdd_irq_owner[i] = NULL;
			}
		}
		FreeLibrary(vdd_modules[handle].hvdd);
		vdd_modules[handle].hvdd = 0;
	}
	/* DispatchCall */
	else if (func == 0x02) {
		WORD handle = CPU_AX - 1;
		if ((handle >= 5) || !vdd_modules[handle].hvdd) {
			return; // ntvdm exits here
		}
		pIntelRegister = (X86_CONTEXT*)(((ULONG_PTR)bytIntelRegister + 15) & ~15);
		vdd_store_intel_register();
#if defined(_MSC_VER) || (defined(__clang__) && (__clang_major__ > 3 || (__clang_major__ == 3 && __clang_minor__ >= 7)))
		__try {
			vdd_modules[handle].dispatch();
		} __except(EXCEPTION_EXECUTE_HANDLER) {
			pIntelRegister->EFlags |= 0x1; // CF = 1
			pIntelRegister->Eax |= 0xffff; // AX = FFFFh
		}
#else
		vdd_modules[handle].dispatch();
#endif
		vdd_restore_intel_register();
	}
}

BYTE getAL()
{
	return CPU_AL;
}

BYTE getAH()
{
	return CPU_AH;
}

WORD getAX()
{
	return CPU_AX;
}

DWORD getEAX()
{
	return CPU_EAX;
}

BYTE getBL()
{
	return CPU_BL;
}

BYTE getBH()
{
	return CPU_BH;
}

WORD getBX()
{
	return CPU_BX;
}

DWORD getEBX()
{
	return CPU_EBX;
}

BYTE getCL()
{
	return CPU_CL;
}

BYTE getCH()
{
	return CPU_CH;
}

WORD getCX()
{
	return CPU_CX;
}

DWORD getECX()
{
	return CPU_ECX;
}

BYTE getDL()
{
	return CPU_DL;
}

BYTE getDH()
{
	return CPU_DH;
}

WORD getDX()
{
	return CPU_DX;
}

DWORD getEDX()
{
	return CPU_EDX;
}

WORD getSP()
{
	return CPU_SP;
}

DWORD getESP()
{
	return CPU_ESP;
}

WORD getBP()
{
	return CPU_BP;
}

DWORD getEBP()
{
	return CPU_EBP;
}

WORD getSI()
{
	return CPU_SI;
}

DWORD getESI()
{
	return CPU_ESI;
}

WORD getDI()
{
	return CPU_DI;
}

DWORD getEDI()
{
	return CPU_EDI;
}

void setAL(BYTE val)
{
	vdd_restore_intel_register();
	CPU_AL = val;
	vdd_store_intel_register();
}

void setAH(BYTE val)
{
	vdd_restore_intel_register();
	CPU_AH = val;
	vdd_store_intel_register();
}

void setAX(WORD val)
{
	vdd_restore_intel_register();
	CPU_AX = val;
	vdd_store_intel_register();
}

void setEAX(DWORD val)
{
	vdd_restore_intel_register();
	CPU_EAX = val;
	vdd_store_intel_register();
}

void setBL(BYTE val)
{
	vdd_restore_intel_register();
	CPU_BL = val;
	vdd_store_intel_register();
}

void setBH(BYTE val)
{
	vdd_restore_intel_register();
	CPU_BH = val;
	vdd_store_intel_register();
}

void setBX(WORD val)
{
	vdd_restore_intel_register();
	CPU_BX = val;
	vdd_store_intel_register();
}

void setEBX(DWORD val)
{
	vdd_restore_intel_register();
	CPU_EBX = val;
	vdd_store_intel_register();
}

void setCL(BYTE val)
{
	vdd_restore_intel_register();
	CPU_CL = val;
	vdd_store_intel_register();
}

void setCH(BYTE val)
{
	vdd_restore_intel_register();
	CPU_CH = val;
	vdd_store_intel_register();
}

void setCX(WORD val)
{
	vdd_restore_intel_register();
	CPU_CX = val;
	vdd_store_intel_register();
}

void setECX(DWORD val)
{
	vdd_restore_intel_register();
	CPU_ECX = val;
	vdd_store_intel_register();
}

void setDL(BYTE val)
{
	vdd_restore_intel_register();
	CPU_DL = val;
	vdd_store_intel_register();
}

void setDH(BYTE val)
{
	vdd_restore_intel_register();
	CPU_DH = val;
	vdd_store_intel_register();
}

void setDX(WORD val)
{
	vdd_restore_intel_register();
	CPU_DX = val;
	vdd_store_intel_register();
}

void setEDX(DWORD val)
{
	vdd_restore_intel_register();
	CPU_EDX = val;
	vdd_store_intel_register();
}

void setSP(WORD val)
{
	vdd_restore_intel_register();
	CPU_SP = val;
	vdd_store_intel_register();
}

void setESP(DWORD val)
{
	vdd_restore_intel_register();
	CPU_ESP = val;
	vdd_store_intel_register();
}

void setBP(WORD val)
{
	vdd_restore_intel_register();
	CPU_BP = val;
	vdd_store_intel_register();
}

void setEBP(DWORD val)
{
	vdd_restore_intel_register();
	CPU_EBP = val;
	vdd_store_intel_register();
}

void setSI(WORD val)
{
	vdd_restore_intel_register();
	CPU_SI = val;
	vdd_store_intel_register();
}

void setESI(DWORD val)
{
	vdd_restore_intel_register();
	CPU_ESI = val;
	vdd_store_intel_register();
}

void setDI(WORD val)
{
	vdd_restore_intel_register();
	CPU_DI = val;
	vdd_store_intel_register();
}

void setEDI(DWORD val)
{
	vdd_restore_intel_register();
	CPU_EDI = val;
	vdd_store_intel_register();
}

WORD getDS()
{
	return CPU_DS;
}

WORD getES()
{
	return CPU_ES;
}

WORD getCS()
{
	return CPU_CS;
}

WORD getSS()
{
	return CPU_SS;
}

WORD getFS()
{
	return CPU_FS;
}

WORD getGS()
{
	return CPU_GS;
}

void setDS(WORD val)
{
	vdd_restore_intel_register();
	CPU_DS = val;
	vdd_store_intel_register();
}

void setES(WORD val)
{
	vdd_restore_intel_register();
	CPU_ES = val;
	vdd_store_intel_register();
}

void setCS(WORD val)
{
	vdd_restore_intel_register();
	CPU_CS = val;
	vdd_store_intel_register();
}

void setSS(WORD val)
{
	vdd_restore_intel_register();
	CPU_SS = val;
	vdd_store_intel_register();
}

void setFS(WORD val)
{
	vdd_restore_intel_register();
	CPU_FS = val;
	vdd_store_intel_register();
}

void setGS(WORD val)
{
	vdd_restore_intel_register();
	CPU_GS = val;
	vdd_store_intel_register();
}

WORD getIP()
{
	return CPU_EIP;
}

DWORD getEIP()
{
	return CPU_EIP;
}

void setIP(WORD val)
{
	vdd_restore_intel_register();
	CPU_EIP = (CPU_EIP & ~0xffff) | val;
	vdd_store_intel_register();
}

void setEIP(DWORD val)
{
	vdd_restore_intel_register();
	CPU_EIP = val;
	vdd_store_intel_register();
}

DWORD getCF()
{
	return CPU_C_FLAG;
}

DWORD getPF()
{
	return CPU_P_FLAG;
}

DWORD getAF()
{
	return CPU_A_FLAG;
}

DWORD getZF()
{
	return CPU_Z_FLAG;
}

DWORD getSF()
{
	return CPU_S_FLAG;
}

DWORD getIF()
{
	return CPU_I_FLAG;
}

DWORD getDF()
{
	return CPU_D_FLAG;
}

DWORD getOF()
{
	return CPU_O_FLAG;
}

void setCF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_C_FLAG(val);
	vdd_store_intel_register();
}

void setPF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_P_FLAG(val);
	vdd_store_intel_register();
}

void setAF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_A_FLAG(val);
	vdd_store_intel_register();
}

void setZF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_Z_FLAG(val);
	vdd_store_intel_register();
}

void setSF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_S_FLAG(val);
	vdd_store_intel_register();
}

void setIF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_I_FLAG(val);
	vdd_store_intel_register();
}

void setDF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_D_FLAG(val);
	vdd_store_intel_register();
}

void setOF(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_O_FLAG(val);
	vdd_store_intel_register();
}

DWORD getEFLAGS()
{
	return CPU_EFLAG;
}

void setEFLAGS(DWORD val)
{
	vdd_restore_intel_register();
	CPU_SET_EFLAG(val);
	vdd_store_intel_register();
}

WORD getMSW()
{
	return CPU_CR0;
}

void setMSW(WORD val)
{
	vdd_restore_intel_register();
	CPU_SET_CR0((CPU_CR0 & ~0xffff) | val);
	vdd_store_intel_register();
}

void vdd_store_intel_register()
{
	memset(pIntelRegister, 0, sizeof(X86_CONTEXT));
	
	pIntelRegister->ContextFlags  = 0x00010000; // Intel 386
	pIntelRegister->ContextFlags |= 0x00000010; // DR0, DR1, DR2, DR3, DR6, DR7
	pIntelRegister->ContextFlags |= 0x00000004; // DS, ES, FS, GS
	pIntelRegister->ContextFlags |= 0x00000002; // AX, BX, CX, DX, SI, DI
	pIntelRegister->ContextFlags |= 0x00000001; // SS:SP, CS:IP, FLAGS, BP
	
	pIntelRegister->Dr0    = CPU_DR(0);
	pIntelRegister->Dr1    = CPU_DR(1);
	pIntelRegister->Dr2    = CPU_DR(2);
	pIntelRegister->Dr3    = CPU_DR(3);
	pIntelRegister->Dr6    = CPU_DR(6);
	pIntelRegister->Dr7    = CPU_DR(7);
	pIntelRegister->SegGs  = CPU_GS;
	pIntelRegister->SegFs  = CPU_FS;
	pIntelRegister->SegEs  = CPU_ES;
	pIntelRegister->SegDs  = CPU_DS;
	pIntelRegister->Edi    = CPU_EDI;
	pIntelRegister->Esi    = CPU_ESI;
	pIntelRegister->Ebx    = CPU_EBX;
	pIntelRegister->Edx    = CPU_EDX;
	pIntelRegister->Ecx    = CPU_ECX;
	pIntelRegister->Eax    = CPU_EAX;
	pIntelRegister->Ebp    = CPU_EBP;
	pIntelRegister->Eip    = CPU_EIP;
	pIntelRegister->SegCs  = CPU_CS;
	pIntelRegister->EFlags = CPU_EFLAG;
	pIntelRegister->Esp    = CPU_ESP;
	pIntelRegister->SegSs  = CPU_SS;
	
#if defined(SUPPORT_FPU)
	pIntelRegister->ContextFlags |= 0x00000008; // FPU
	
	pIntelRegister->FloatSave.ControlWord   = FPU_CTRLWORD;
	pIntelRegister->FloatSave.StatusWord    = FPU_STATUSWORD;
	pIntelRegister->FloatSave.TagWord       = FPU_TAGWORD;
	pIntelRegister->FloatSave.ErrorOffset   = FPU_INSTPTR_OFFSET;
	pIntelRegister->FloatSave.ErrorSelector = FPU_INSTPTR_SEG;
	pIntelRegister->FloatSave.DataOffset    = FPU_DATAPTR_OFFSET;
	pIntelRegister->FloatSave.DataSelector  = FPU_DATAPTR_SEG;
	for (int n = 0; n < 8; n++) {
		for (int i = 0; i < 10; i++) {
			pIntelRegister->FloatSave.RegisterArea[n * 10 + i] = FPU_REG(n, i);
		}
	}
	pIntelRegister->FloatSave.Cr0NpxState   = (CPU_CR0 & 0xffff) | (FPU_STATUSWORD << 16);
#endif
}

void vdd_restore_intel_register()
{
	CPU_DR(0) = pIntelRegister->Dr0;
	CPU_DR(1) = pIntelRegister->Dr1;
	CPU_DR(2) = pIntelRegister->Dr2;
	CPU_DR(3) = pIntelRegister->Dr3;
	CPU_DR(6) = pIntelRegister->Dr6;
	CPU_DR(7) = pIntelRegister->Dr7;
	CPU_GS    = pIntelRegister->SegGs;
	CPU_FS    = pIntelRegister->SegFs;
	CPU_ES    = pIntelRegister->SegEs;
	CPU_DS    = pIntelRegister->SegDs;
	CPU_EDI   = pIntelRegister->Edi;
	CPU_ESI   = pIntelRegister->Esi;
	CPU_EBX   = pIntelRegister->Ebx;
	CPU_EDX   = pIntelRegister->Edx;
	CPU_ECX   = pIntelRegister->Ecx;
	CPU_EAX   = pIntelRegister->Eax;
	CPU_EBP   = pIntelRegister->Ebp;
	CPU_EIP   = pIntelRegister->Eip;
	CPU_CS    = pIntelRegister->SegCs;
//	CPU_EFLAG = pIntelRegister->EFlags;
	CPU_SET_EFLAG(pIntelRegister->EFlags);
	CPU_ESP   = pIntelRegister->Esp;
	CPU_SS    = pIntelRegister->SegSs;
	
#if defined(SUPPORT_FPU)
	FPU_CTRLWORD       = pIntelRegister->FloatSave.ControlWord;
	FPU_STATUSWORD     = pIntelRegister->FloatSave.StatusWord;
	FPU_TAGWORD        = pIntelRegister->FloatSave.TagWord;
	FPU_INSTPTR_OFFSET = pIntelRegister->FloatSave.ErrorOffset;
	FPU_INSTPTR_SEG    = pIntelRegister->FloatSave.ErrorSelector;
	FPU_DATAPTR_OFFSET = pIntelRegister->FloatSave.DataOffset;
	FPU_DATAPTR_SEG    = pIntelRegister->FloatSave.DataSelector;
	for (int n = 0; n < 8; n++) {
		for (int i = 0; i < 10; i++) {
//			FPU_REG(n, i) = pIntelRegister->FloatSave.RegisterArea[n * 10 + i];
			SET_FPU_REG(n, i, pIntelRegister->FloatSave.RegisterArea[n * 10 + i]);
		}
	}
	CPU_CR0 = (CPU_CR0 & ~0xffff) | (pIntelRegister->FloatSave.Cr0NpxState & 0xffff);
#endif
}

PVOID getIntelRegistersPointer()
{
	return pIntelRegister;
}

PBYTE MGetVdmPointer(DWORD addr, DWORD size, BOOL protmode)
{
	// NOTE: ReactOS ignores protmode and always translates address as real mode
	if (protmode) {
		// NOTE: i386 may not be protected mode now :-(
		addr = CPU_TRANS_CODE_ADDR(HIWORD(addr), LOWORD(addr));
	} else {
		addr = (HIWORD(addr) << 4) + LOWORD(addr);
	}
	return mem + addr;
}

PBYTE VdmMapFlat(WORD seg, DWORD ofs, VDM_MODE mode)
{
	DWORD addr;
	
	// NOTE: ReactOS ignores mode and always translates address as real mode
	if (mode == VDM_PM) {
		// NOTE: i386 may not be protected mode now :-(
		addr = CPU_TRANS_CODE_ADDR(seg, ofs);
	} else {
		addr = (seg << 4) + (ofs & 0xffff);
	}
	return mem + addr;
}

BOOL VDDInstallMemoryHook(HANDLE hvdd, PVOID addr, DWORD size, PVDD_MEMORY_HANDLER handler)
{
	DWORD offset = (ULONG_PTR)addr - (ULONG_PTR)mem;
	DWORD first = offset >> 12;
	DWORD last = (offset + size - 1) >> 12;
	
	if (!vdd_mem) {
		vdd_mem = (vdd_mem_t *)calloc(MAX_MEM_PAGE, sizeof(vdd_mem_t));
	}
	if (!vdd_mem) {
		return FALSE;
	}
	for (DWORD page = first; page <= last; page++) {
		if ((vdd_mem + page)->hvdd && (vdd_mem + page)->hvdd != hvdd) {
			return FALSE;
		}
	}
	for (DWORD page = first; page <= last; page++) {
		if (!(vdd_mem + page)->hvdd) {
			(vdd_mem + page)->hvdd = hvdd;
			(vdd_mem + page)->mem = NULL;
		}
		(vdd_mem + page)->handler = handler;
	}
	return TRUE;
}

BOOL VDDDeInstallMemoryHook(HANDLE hvdd, PVOID addr, DWORD size)
{
	DWORD offset = (ULONG_PTR)addr - (ULONG_PTR)mem;
	DWORD first = offset >> 12;
	DWORD last = (offset + size - 1) >> 12;
	
	if (!vdd_mem) {
		return FALSE;
	}
	for (DWORD page = first; page <= last; page++) {
		if ((vdd_mem + page)->hvdd == hvdd) {
			if ((vdd_mem + page)->mem) {
				VirtualFree((vdd_mem + page)->mem, 0, MEM_RELEASE);
				(vdd_mem + page)->mem = NULL;
			}
			(vdd_mem + page)->hvdd = NULL;
		}
	}
	return TRUE;
}

BOOL VDDAllocMem(HANDLE hvdd, PVOID addr, DWORD size)
{
	DWORD offset = (ULONG_PTR)addr - (ULONG_PTR)mem;
	DWORD first = offset >> 12;
	DWORD last = (offset + size - 1) >> 12;
	
	if (!vdd_mem) {
		return FALSE;
	}
	for (DWORD page = first; page <= last; page++) {
		if ((vdd_mem + page)->hvdd != hvdd) {
			return FALSE;
		}
	}
	for (DWORD page = first; page <= last; page++) {
		if (!(vdd_mem + page)->mem) {
			(vdd_mem + page)->mem = (BYTE *)VirtualAlloc(NULL, 0x1000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
		}
	}
	addr = mem + offset;
	return TRUE;
}

BOOL VDDFreeMem(HANDLE hvdd, PVOID addr, DWORD size)
{
	DWORD offset = (ULONG_PTR)addr - (ULONG_PTR)mem;
	DWORD first = offset >> 12;
	DWORD last = (offset + size - 1) >> 12;
	
	if (!vdd_mem) {
		return FALSE;
	}
	for (DWORD page = first; page <= last; page++) {
		if ((vdd_mem + page)->hvdd != hvdd) {
			return FALSE;
		}
	}
	for (DWORD page = first; page <= last; page++) {
		if ((vdd_mem + page)->mem) {
			VirtualFree((vdd_mem + page)->mem, 0, MEM_RELEASE);
			(vdd_mem + page)->mem = NULL;
		}
	}
	addr = mem + offset;
	return TRUE;
}

void VDDSimulateInterrupt(int ms, BYTE line, int count)
{
	// protected mode programs need the isr bit set to avoid confusing irqs with faults in int 8-f
	if ((ms == 0 || ms == 1) && (line >= 0 && line < 8) && (count > 0)) {
		pic_req(ms, line, 1);
	}
}

WORD VDDReserveIrqLine(HANDLE hvdd, WORD line)
{
	if (hvdd != NULL) {
		if (line == 0xffff) {
			// IRQ lines below are unsed in MS-DOS Player:
			//	IRQ  0: System Timer
			//	IRQ  1: Keyboard
			//	IRQ  3: COM2 or COM4
			//	IRQ  4: COM1 or COM3
			//	IRQ 12: PS/2 Mouse
			for (int i = 0; i < 16; i++) {
				if (i == 0 || i == 1 || i == 3 || i == 4 || i == 12) {
					continue;
				}
				if (vdd_irq_owner[i] == NULL) {
					line = i;
					break;
				}
			}
		}
		if (line < 16 && vdd_irq_owner[line] == NULL) {
			vdd_irq_owner[line] = hvdd;
			return line;
		}
	}
	return 0xffff;
}

BOOL VDDReleaseIrqLine(HANDLE hvdd, WORD line)
{
	if (hvdd != NULL) {
		if (line < 16 && vdd_irq_owner[line] == hvdd) {
			vdd_irq_owner[line] = NULL;
			return TRUE;
		}
	}
	return FALSE;
}

BOOL VDDInstallIOHook(HANDLE hvdd, WORD cPortRange, PVDD_IO_PORTRANGE pPortRange, PVDD_IO_HANDLERS IOhandler)
{
	int handle = (int)hvdd;
	int found = -1;
	for (int i = 0; i < 5; i++) {
		if (!vdd_io[i].hvdd) {
			found = i;
		}
		if (vdd_io[i].hvdd == hvdd) {
			return FALSE;
		}
	}
	if (found == -1 || !IOhandler->inb_handler || !IOhandler->outb_handler) {
		return FALSE;
	}
	if ((vdd_io[found].io_range = (PVDD_IO_PORTRANGE)HeapAlloc(GetProcessHeap(), 0, cPortRange * sizeof(VDD_IO_PORTRANGE))) == NULL) {
		return FALSE;
	}
	vdd_io[found].hvdd = hvdd;
	memcpy(&vdd_io[found].io_funcs, IOhandler, sizeof(VDD_IO_HANDLERS));
	vdd_io[found].io_range_len = cPortRange;
	memcpy(vdd_io[found].io_range, pPortRange, cPortRange * sizeof(VDD_IO_PORTRANGE));
	return TRUE;
}

void VDDDeInstallIOHook(HANDLE hvdd, WORD cPortRange, PVDD_IO_PORTRANGE pPortRange)
{
	int i;
	for (i = 0; i < 5; i++) {
		if (hvdd == vdd_io[i].hvdd) {
			break;
		}
	}
	if (i >= 5) {
		return;
	}
	if (vdd_io[i].io_range) {
		HeapFree(GetProcessHeap(), 0, vdd_io[i].io_range);
		vdd_io[i].io_range = NULL;
	}
	vdd_io[i].hvdd = NULL;
}

DWORD VDDRequestDMA(HANDLE hvdd, WORD ch, PVOID buf, DWORD len)
{
	if (ch < 8) {
		WORD c = ch >> 2;
		ch &= 3;
		UINT8 bit = 1 << ch;
		UINT32 addr = dma[c].ch[ch].areg.w | (dma[c].ch[ch].pagereg << 16);
		PBYTE buffer = (PBYTE)buf;
		if(c) {
			len &= ~1; // word access: make len even value
		}
		DWORD remain = len;
		
		dma[c].req |= bit;
		
		while((dma[c].req & bit) && !(dma[c].mask & bit) && remain > 0) {
			if(ch == 0 && (dma[c].cmd & 0x01)) {
				// memory -> memory
				UINT32 saddr = dma[c].ch[0].areg.w | (dma[c].ch[0].pagereg << 16);
				UINT32 daddr = dma[c].ch[1].areg.w | (dma[c].ch[1].pagereg << 16);
				
				if(c == 0) {
					dma[c].tmp = read_byte(saddr);
					write_byte(daddr, dma[c].tmp);
				} else {
					dma[c].tmp = read_word(saddr << 1);
					write_word(daddr << 1, dma[c].tmp);
				}
				if(!(dma[c].cmd & 0x02)) {
					if(dma[c].ch[0].mode & 0x20) {
						dma[c].ch[0].areg.w--;
						if(dma[c].ch[0].areg.w == 0xffff) {
							dma[c].ch[0].pagereg--;
						}
					} else {
						dma[c].ch[0].areg.w++;
						if(dma[c].ch[0].areg.w == 0) {
							dma[c].ch[0].pagereg++;
						}
					}
				}
				if(dma[c].ch[1].mode & 0x20) {
					dma[c].ch[1].areg.w--;
					if(dma[c].ch[1].areg.w == 0xffff) {
						dma[c].ch[1].pagereg--;
					}
				} else {
					dma[c].ch[1].areg.w++;
					if(dma[c].ch[1].areg.w == 0) {
						dma[c].ch[1].pagereg++;
					}
				}
				
				// check dma condition
				if(dma[c].ch[0].creg.w-- == 0) {
					if(dma[c].ch[0].mode & 0x10) {
						// self initialize
						dma[c].ch[0].areg.w = dma[c].ch[0].bareg.w;
						dma[c].ch[0].creg.w = dma[c].ch[0].bcreg.w;
					} else {
//						dma[c].mask |= bit;
					}
				}
				if(dma[c].ch[1].creg.w-- == 0) {
					// terminal count
					if(dma[c].ch[1].mode & 0x10) {
						// self initialize
						dma[c].ch[1].areg.w = dma[c].ch[1].bareg.w;
						dma[c].ch[1].creg.w = dma[c].ch[1].bcreg.w;
					} else {
						dma[c].mask |= bit;
					}
					dma[c].req &= ~bit;
					dma[c].tc |= bit;
				}
			} else {
				UINT32 dma_addr = dma[c].ch[ch].areg.w | (dma[c].ch[ch].pagereg << 16);
				
				if((dma[c].ch[ch].mode & 0x0c) == 0x00) {
					// verify
				} else if((dma[c].ch[ch].mode & 0x0c) == 0x04) {
					// io -> memory
					if(c == 0) {
						dma[c].tmp = *buffer++;
						remain--;
						write_byte(dma_addr, dma[c].tmp);
					} else {
						dma[c].tmp  = *buffer++;
						dma[c].tmp |= *buffer++ < 8;
						remain -= 2;
						write_word(dma_addr << 1, dma[c].tmp);
					}
				} else if((dma[c].ch[ch].mode & 0x0c) == 0x08) {
					// memory -> io
					if(c == 0) {
						dma[c].tmp = read_byte(dma_addr);
						*buffer++ = dma[c].tmp;
						remain--;
					} else {
						dma[c].tmp = read_word(dma_addr << 1);
						*buffer++ = dma[c].tmp;
						*buffer++ = dma[c].tmp >> 8;
						remain -= 2;
					}
				}
				if(dma[c].ch[ch].mode & 0x20) {
					dma[c].ch[ch].areg.w--;
					if(dma[c].ch[ch].areg.w == 0xffff) {
						dma[c].ch[ch].pagereg--;
					}
				} else {
					dma[c].ch[ch].areg.w++;
					if(dma[c].ch[ch].areg.w == 0) {
						dma[c].ch[ch].pagereg++;
					}
				}
				
				// check dma condition
				if(dma[c].ch[ch].creg.w-- == 0) {
					// terminal count
					if(dma[c].ch[ch].mode & 0x10) {
						// self initialize
						dma[c].ch[ch].areg.w = dma[c].ch[ch].bareg.w;
						dma[c].ch[ch].creg.w = dma[c].ch[ch].bcreg.w;
					} else {
						dma[c].mask |= bit;
					}
					dma[c].req &= ~bit;
					dma[c].tc |= bit;
				}
			}
		}
		SetLastError(ERROR_SUCCESS);
		return len - remain;
	} else {
		SetLastError(ERROR_INVALID_ADDRESS);
		return 0;
	}
}

BOOL VDDQueryDMA(HANDLE hvdd, WORD ch, PVDD_DMA_INFO info)
{
	if (ch < 8) {
		WORD c = ch >> 2;
		ch &= 3;
		info->addr = dma[c].ch[ch].areg.w;
		info->count = dma[c].ch[ch].creg.w;
		info->page = dma[c].ch[ch].pagereg;
		info->status = (dma[c].req << 4) | dma[c].tc;
		info->mode = dma[c].ch[ch].mode;
		info->mask = dma[c].mask;
		return TRUE;
	} else {
		SetLastError(ERROR_INVALID_ADDRESS);
		return FALSE;
	}
}

BOOL VDDSetDMA(HANDLE hvdd, WORD ch, WORD flag, PVDD_DMA_INFO info)
{
	if (ch < 8) {
		WORD c = ch >> 2;
		ch &= 3;
		if (flag & 1) {
			dma[c].ch[ch].areg.w = info->addr;
		}
		if (flag & 2) {
			dma[c].ch[ch].creg.w = info->count;
		}
		if (flag & 4) {
			dma[c].ch[ch].pagereg = info->page;
		}
		if (flag & 8) {
			dma[c].req = info->status >> 4;
			dma[c].tc = info->status & 0x0f;
		}
		return TRUE;
	} else {
		SetLastError(ERROR_INVALID_ADDRESS);
		return FALSE;
	}
}

void VDDSimulate16()
{
	vdd_restore_intel_register();
	while (!(msdos_stat & (REQ_EXIT | REQ_UNSIM16))) {
		hardware_run_cpu();
	}
	vdd_store_intel_register();
	msdos_stat &= ~REQ_UNSIM16;
}

void VDDTerminateVDM(void)
{
	msdos_stat |= REQ_EXIT;
}

BOOL VDDInstallUserHook(HANDLE hvdd, PFNVDD_UCREATE ucr_Handler, PFNVDD_UTERMINATE uterm_Handler, PFNVDD_UBLOCK ublock_handler, PFNVDD_URESUME uresume_handler)
{
	// Try to locate the handle
	for (int i = 0; i < 5; i++) {
		if (vdd_modules[i].hvdd == hvdd) {
			vdd_modules[i].ucr_Handler = ucr_Handler;
			vdd_modules[i].uterm_Handler = uterm_Handler;
			vdd_modules[i].ublock_handler = ublock_handler;
			vdd_modules[i].uresume_handler = uresume_handler;
			return TRUE;
		}
	}
	// If not found, try to add it
	for (int i = 0; i < 5; i++) {
		if (!vdd_modules[i].hvdd) {
			vdd_modules[i].hvdd = (HMODULE)hvdd;
			vdd_modules[i].ucr_Handler = ucr_Handler;
			vdd_modules[i].uterm_Handler = uterm_Handler;
			vdd_modules[i].ublock_handler = ublock_handler;
			vdd_modules[i].uresume_handler = uresume_handler;
			return TRUE;
		}
	}
	return FALSE;
}

BOOL VDDDeInstallUserHook(HANDLE hvdd)
{
	for (int i = 0; i < 5; i++) {
		if (vdd_modules[i].hvdd == hvdd) {
			vdd_modules[i].ucr_Handler = NULL;
			vdd_modules[i].uterm_Handler = NULL;
			vdd_modules[i].ublock_handler = NULL;
			vdd_modules[i].uresume_handler = NULL;
			return TRUE;
		}
	}
	return FALSE;
}

SHORT VDDAllocateDosHandle(ULONG pPDB, PVOID* ppSFT, PVOID* ppJFT)
{
	if(pPDB == 0) {
		pPDB = current_psp;
	}
	psp_t *psp = (psp_t *)(mem + (pPDB << 4));
	
	// JSF length is 20 in PSP, and extended JFT is not supported :-(
	for(int i = 0; i < 20; i++) {
		if(psp->file_table[i] == 0xff) {
			int fd = -1;
			for(int j = 0; j < max_files; j++) {
				if(!file_handler[j].valid) {
					fd = j;
					break;
				}
			}
			if(fd != -1) {
				sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
				memset(sft, 0, sizeof(sft_t));
				sft->ref_count = 1;
				file_handler[fd].valid = 1;
				file_handler[fd].nt_handle = INVALID_HANDLE_VALUE;
				
				if(ppSFT) {
					*ppSFT = sft;
				}
				if(ppJFT) {
					*ppJFT = psp->file_table;
				}
				psp->file_table[i] = fd;
				return (SHORT)i;
			}
		}
	}
	if(ppSFT) {
		*ppSFT = NULL;
	}
	if(ppJFT) {
		*ppJFT = NULL;
	}
	return (SHORT)-1;
}

BOOL VDDReleaseDosHandle(ULONG pPDB, SHORT hFile)
{
	if(pPDB == 0) {
		pPDB = current_psp;
	}
	psp_t *psp = (psp_t *)(mem + (pPDB << 4));
	
	if(hFile >= 0 && hFile < 20 && psp->file_table[hFile] != 0xff) {
		int fd = psp->file_table[hFile];
		if(fd >= 0 && fd < max_files) {
			sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
			if(sft->ref_count > 0) {
				sft->ref_count--;
			}
			if(sft->ref_count == 0) {
				memset(sft, 0, sizeof(sft_t));
				file_handler[fd].valid = 0;
			}
		}
		psp->file_table[hFile] = 0xff;
		return TRUE;
	}
	return FALSE;
}

void VDDAssociateNtHandle(PVOID pSFT, HANDLE h32File, WORD wAccess)
{
	for(int fd = 0; fd < max_files; fd++) {
		sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
		if(pSFT == (PVOID)sft) {
			file_handler[fd].nt_handle = h32File;
			// dwAccess:
			// -------- -----xxx	Access Mode
			// -------- -xxx----	Sharing Mode
			// -------- x-------	Inheritance Flag
			if(wAccess & 0x80) {
				sft->dev_info |=  0x1000;
			} else {
				sft->dev_info &= ~0x1000;
			}
			sft->open_mode = (sft->open_mode & 0xff00) | (wAccess & 0xff);
			break;
		}
	}
}

HANDLE VDDRetrieveNtHandle(ULONG pPDB, SHORT hFile, PVOID* ppSFT, PVOID* ppJFT)
{
	if(pPDB == 0) {
		pPDB = current_psp;
	}
	psp_t *psp = (psp_t *)(mem + (pPDB << 4));
	
	if(hFile >= 0 && hFile < 20 && psp->file_table[hFile] != 0xff) {
		int fd = psp->file_table[hFile];
		if(fd >= 0 && fd < max_files) {
			if(ppSFT) {
				sft_t *sft = (sft_t *)(mem + SFT_TOP + 6 + sizeof(sft_t) * fd);
				*ppSFT = sft;
			}
			if(ppJFT) {
				*ppJFT = psp->file_table;
			}
			return file_handler[fd].nt_handle;
		}
	}
	if(ppSFT) {
		*ppSFT = NULL;
	}
	if(ppJFT) {
		*ppJFT = NULL;
	}
	return INVALID_HANDLE_VALUE;
}

// I confirmed the behavior of VdmParametersInfo() and VdmGetParametersInfoError() on Windows 2000

BOOL VdmParametersInfo(VDM_INFO_TYPE infotype, PVOID pBuffer, ULONG cbBufferSize)
{
	// It seems return-value of VdmGetParametersInfoError() never be reset even if VdmParametersInfo() succeeds
//	VdmParametersInfoError = VDM_NO_ERROR;
	
	switch(infotype) {
	case VDM_GET_TICK_COUNT:
		if(cbBufferSize == 8) {
			// It seems to return sec and usec as DWORD values
			// NOTE: usec value is always (n * 1000), so it is better to use QueryPerformanceCounter()
			DWORD time = timeGetTime();
			((DWORD *)pBuffer)[0] = (time / 1000);
			((DWORD *)pBuffer)[1] = (time % 1000) * 1000;
			return TRUE;
		} else {
			VdmParametersInfoError = VDM_ERROR_INVALID_BUFFER_SIZE;
		}
		break;
	case VDM_GET_TIMER0_INITIAL_COUNT:
		if(cbBufferSize == 4) {
			*(DWORD *)pBuffer = PIT_COUNT_VALUE(0);
			return TRUE;
		} else {
			VdmParametersInfoError = VDM_ERROR_INVALID_BUFFER_SIZE;
		}
		break;
	case VDM_GET_LAST_UPDATED_TIMER0_COUNT:
		if(cbBufferSize == 2) {
			if(!pit[0].count_latched) {
				pit_latch_count(0);
			}
			*(WORD *)pBuffer = pit[0].latch;
			return TRUE;
		} else {
			VdmParametersInfoError = VDM_ERROR_INVALID_BUFFER_SIZE;
		}
		break;
	case VDM_LATCH_TIMER0_COUNT:
		if(cbBufferSize == 2) {
			pit_latch_count(0);
			*(WORD *)pBuffer = pit[0].latch;
			return TRUE;
		} else {
			VdmParametersInfoError = VDM_ERROR_INVALID_BUFFER_SIZE;
		}
		break;
	case VDM_SET_NEXT_TIMER0_COUNT:
		if(cbBufferSize == 2) {
			// When succeeded, I found pBuffer value is CCCCh uing debug build of vdd dll
			// It seems this command does nothing and pBuffer is not updated
			return TRUE;
		} else {
			VdmParametersInfoError = VDM_ERROR_INVALID_BUFFER_SIZE;
		}
		break;
	default:
		VdmParametersInfoError = VDM_ERROR_INVALID_FUNCTION;
		break;
	}
	return FALSE;
}

// NOTE: nt_vdd.h says return-value type is VDM_INFO_TYPE, but I believe this is simply the typo

VDM_ERROR_TYPE VdmGetParametersInfoError(VOID)
{
	return VdmParametersInfoError;
}

BOOL vdd_io_read(int port, int size, void *val)
{
	for (int i = 0; i < 5; i++) {
		if (vdd_io[i].hvdd) {
			for (int j = 0; j < vdd_io[i].io_range_len; j++) {
				if ((vdd_io[i].io_range[j].First <= port) && (vdd_io[i].io_range[j].Last >= port)) {
					switch (size) {
						case 2:
							if (vdd_io[i].io_funcs.inw_handler) {
								vdd_io[i].io_funcs.inw_handler(port, (WORD *)val);
							} else {
								vdd_io[i].io_funcs.inb_handler(port, (BYTE *)val);
								vdd_io[i].io_funcs.inb_handler(port + 1, ((BYTE *)val) + 1);
							}
							break;
						case 1:
							vdd_io[i].io_funcs.inb_handler(port, (BYTE *)val);
							break;
					}
					return TRUE;
				}
			}
		}
	}
	return FALSE;
}

BOOL vdd_io_write(int port, int size, WORD val)
{
	for (int i = 0; i < 5; i++) {
		if (vdd_io[i].hvdd) {
			for (int j = 0; j < vdd_io[i].io_range_len; j++) {
				if ((vdd_io[i].io_range[j].First <= port) && (vdd_io[i].io_range[j].Last >= port)) {
					switch (size) {
						case 2:
							if (vdd_io[i].io_funcs.outw_handler) {
								vdd_io[i].io_funcs.outw_handler(port, val);
							} else {
								vdd_io[i].io_funcs.outb_handler(port, val);
								vdd_io[i].io_funcs.outb_handler(port + 1, val >> 8);
							}
							break;
						case 1:
							vdd_io[i].io_funcs.outb_handler(port, val);
							break;
					}
					return TRUE;
				}
			}
		}
	}
	return FALSE;
}

void vdd_init_table(PVDD_FUNC_TABLE ptr)
{
	ptr->getAL = getAL;
	ptr->getAH = getAH;
	ptr->getAX = getAX;
	ptr->getEAX = getEAX;
	ptr->getBL = getBL;
	ptr->getBH = getBH;
	ptr->getBX = getBX;
	ptr->getEBX = getEBX;
	ptr->getCL = getCL;
	ptr->getCH = getCH;
	ptr->getCX = getCX;
	ptr->getECX = getECX;
	ptr->getDL = getDL;
	ptr->getDH = getDH;
	ptr->getDX = getDX;
	ptr->getEDX = getEDX;
	ptr->getSP = getSP;
	ptr->getESP = getESP;
	ptr->getBP = getBP;
	ptr->getEBP = getEBP;
	ptr->getSI = getSI;
	ptr->getESI = getESI;
	ptr->getDI = getDI;
	ptr->getEDI = getEDI;
	ptr->setAL = setAL;
	ptr->setAH = setAH;
	ptr->setAX = setAX;
	ptr->setEAX = setEAX;
	ptr->setBL = setBL;
	ptr->setBH = setBH;
	ptr->setBX = setBX;
	ptr->setEBX = setEBX;
	ptr->setCL = setCL;
	ptr->setCH = setCH;
	ptr->setCX = setCX;
	ptr->setECX = setECX;
	ptr->setDL = setDL;
	ptr->setDH = setDH;
	ptr->setDX = setDX;
	ptr->setEDX = setEDX;
	ptr->setSP = setSP;
	ptr->setESP = setESP;
	ptr->setBP = setBP;
	ptr->setEBP = setEBP;
	ptr->setSI = setSI;
	ptr->setESI = setESI;
	ptr->setDI = setDI;
	ptr->setEDI = setEDI;
	ptr->getDS = getDS;
	ptr->getES = getES;
	ptr->getCS = getCS;
	ptr->getSS = getSS;
	ptr->getFS = getFS;
	ptr->getGS = getGS;
	ptr->setDS = setDS;
	ptr->setES = setES;
	ptr->setCS = setCS;
	ptr->setSS = setSS;
	ptr->setFS = setFS;
	ptr->setGS = setGS;
	ptr->getIP = getIP;
	ptr->getEIP = getEIP;
	ptr->setIP = setIP;
	ptr->setEIP = setEIP;
	ptr->getCF = getCF;
	ptr->getPF = getPF;
	ptr->getAF = getAF;
	ptr->getZF = getZF;
	ptr->getSF = getSF;
	ptr->getIF = getIF;
	ptr->getDF = getDF;
	ptr->getOF = getOF;
	ptr->setCF = setCF;
	ptr->setPF = setPF;
	ptr->setAF = setAF;
	ptr->setZF = setZF;
	ptr->setSF = setSF;
	ptr->setIF = setIF;
	ptr->setDF = setDF;
	ptr->setOF = setOF;
	ptr->getEFLAGS = getEFLAGS;
	ptr->setEFLAGS = setEFLAGS;
	ptr->getMSW = getMSW;
	ptr->setMSW = setMSW;
	ptr->getIntelRegistersPointer = getIntelRegistersPointer;
	ptr->MGetVdmPointer = MGetVdmPointer;
	ptr->VdmMapFlat = VdmMapFlat;
	ptr->VDDInstallMemoryHook = VDDInstallMemoryHook;
	ptr->VDDDeInstallMemoryHook = VDDDeInstallMemoryHook;
	ptr->VDDAllocMem = VDDAllocMem;
	ptr->VDDFreeMem = VDDFreeMem;
	ptr->VDDSimulateInterrupt = VDDSimulateInterrupt;
	ptr->VDDReserveIrqLine = VDDReserveIrqLine;
	ptr->VDDReleaseIrqLine = VDDReleaseIrqLine;
	ptr->VDDInstallIOHook = VDDInstallIOHook;
	ptr->VDDDeInstallIOHook = VDDDeInstallIOHook;
	ptr->VDDRequestDMA = VDDRequestDMA;
	ptr->VDDQueryDMA = VDDQueryDMA;
	ptr->VDDSetDMA = VDDSetDMA;
	ptr->VDDSimulate16 = VDDSimulate16;
	ptr->VDDTerminateVDM = VDDTerminateVDM;
	ptr->VDDInstallUserHook = VDDInstallUserHook;
	ptr->VDDDeInstallUserHook = VDDDeInstallUserHook;
	ptr->VDDAllocateDosHandle = VDDAllocateDosHandle;
	ptr->VDDReleaseDosHandle = VDDReleaseDosHandle;
	ptr->VDDAssociateNtHandle = VDDAssociateNtHandle;
	ptr->VDDRetrieveNtHandle = VDDRetrieveNtHandle;
	ptr->VdmParametersInfo = VdmParametersInfo;
	ptr->VdmGetParametersInfoError = VdmGetParametersInfoError;
}
#endif

// Load device drivers from a list delimited by ";"
void load_devices(char *device_list, int env_seg)
{
	char *token;
	DWORD dwAttrib;

	// Parse device_list
	if(device_list && device_list[0] != '\0'){
		token = my_strtok(device_list, ";");
		while(token) {
			// Check if valid file path
			dwAttrib = MyGetFileAttributesA(token);
			if((dwAttrib != INVALID_FILE_ATTRIBUTES && 
				!(dwAttrib & FILE_ATTRIBUTE_DIRECTORY))){
				// Handle .sys files only
				if(check_file_extension(token, ".SYS"))
				{
					DosLoadDriver(token, env_seg);
				}
			}
			token = my_strtok(NULL, ";");
		}
	}
}

// Load a .sys file into memory and install it
DWORD DosLoadDriver(LPCSTR DriverFile, int env_seg)
{
	DWORD Result = ERROR_SUCCESS;
	char DriveFilePath[MAX_PATH];
	HANDLE FileHandle = INVALID_HANDLE_VALUE, FileMapping = NULL;
	LPBYTE Address = NULL;
	PAIR32 Driver;
	device_t *DriverHeader;
	WORD seg = 0;
	DWORD FileSize;
	DOS_INIT_REQUEST Request;
	sda_t *sda = (sda_t *)(mem + SDA_TOP);
	mcb_t *mcb_driver, *mcb_driver_config;
	const char *tmp;

	my_strcpy_s(DriveFilePath, sizeof(DriveFilePath), DriverFile);
	if(my_access(DriveFilePath, 0) != 0 && my_strchr(DriverFile, ':') == NULL && my_strchr(DriverFile, '\\') == NULL) {
		// Search path in parent environments
		const char *env = msdos_env_get(env_seg, "PATH");
		char token[MAX_PATH];
		while(env != NULL && *env != '\0') {
			if((tmp = my_strchr(env, ';')) != NULL) {
				int len = tmp - env;
				memcpy(token, env, len);
				token[len] = '\0';
				env = tmp + 1;
			} else {
				my_strcpy_s(token, sizeof(token), env);
				env += strlen(env);
			}
			if(token[0] != '\0') {
				my_strcpy_s(DriveFilePath, sizeof(DriveFilePath), msdos_combine_path(token, DriverFile));
				if(my_access(DriveFilePath, 0) == 0) {
					break;
				}
			}
		}
	}

	/* Open a handle to the driver file */
	FileHandle = MyCreateFileA(DriveFilePath,
	                         GENERIC_READ,
	                         FILE_SHARE_READ,
	                         NULL,
	                         OPEN_EXISTING,
	                         FILE_ATTRIBUTE_NORMAL,
	                         NULL);
	if (FileHandle == INVALID_HANDLE_VALUE)
	{
		Result = GetLastError();
		goto Cleanup;
	}

	/* Get the file size */
	FileSize = GetFileSize(FileHandle, NULL);

	/* Allocate DOS memory for the driver. Add one paragraph for driver config MCB and one more for rounding paragraph. */
	if((seg = msdos_mem_alloc(first_mcb, (FileSize >> 4) + 2)) == -1)
	{
		Result = sda->extended_error_code;
		goto Cleanup;
	}

	/* Set the MCB so MEM.exe will show the driver */
	mcb_driver = (mcb_t *)(mem + ((seg - 1) << 4));
	mcb_driver->psp = PSP_SYSTEM;
	mcb_driver->prog_name[0] = 'S';
	mcb_driver->prog_name[1] = 'D';
	mcb_driver->prog_name[2] = '\0';

	/* Add Driver Config subsequent MCB */
	mcb_driver_config = msdos_mcb_create(seg, 'D', seg + 1, mcb_driver->paragraphs - 1);
	tmp = msdos_file_name(DriverFile);
	for(int i = 0; i < 8; i++) {
		if(tmp[i] == '.') {
			mcb_driver_config->prog_name[i] = '\0';
			break;
		} else if(i < 7 && msdos_lead_byte_check(tmp[i])) {
			mcb_driver_config->prog_name[i] = tmp[i];
			i++;
			mcb_driver_config->prog_name[i] = tmp[i];
		} else if(tmp[i] >= 'a' && tmp[i] <= 'z') {
			mcb_driver_config->prog_name[i] = tmp[i] - 'a' + 'A';
		} else {
			mcb_driver_config->prog_name[i] = tmp[i];
		}
	}
	seg++;

	/* Create a mapping object for the file */
	FileMapping = CreateFileMappingA(FileHandle,
	                                NULL,
	                                PAGE_READONLY,
	                                0,
	                                0,
	                                NULL);
	if (FileMapping == NULL)
	{
		Result = GetLastError();
		goto Cleanup;
	}

	/* Map the file into memory */
	Address = (LPBYTE)MapViewOfFile(FileMapping, FILE_MAP_READ, 0, 0, 0);
	if (Address == NULL)
	{
		Result = GetLastError();
		goto Cleanup;
	}

	/* Copy the entire file to the DOS memory */
	Driver.w.l = 0;
	Driver.w.h = seg;
	DriverHeader = (device_t*)FAR_POINTER(Driver);
	memcpy(DriverHeader, Address, FileSize);

	/* Loop through all the drivers in this file */
	while (TRUE)
	{
		if (DriverHeader->attributes & DOS_DEVATTR_CHARACTER)
		{
			/* Send the driver an init request */
			memset(&Request, 0, sizeof(Request));
			Request.Header.RequestLength = sizeof(DOS_INIT_REQUEST);
			Request.Header.CommandCode = DOS_DEVCMD_INIT;
			DosCallDriver(Driver, &Request.Header);

			/* If init was successful, link the driver block */
			if (!(Request.Header.Status & DOS_DEVSTAT_ERROR))
			{
				DosAddDriver(Driver);
			}
			else
			{
			fprintf(stderr, "Error loading driver at %04X:%04X: "
					"Initialization routine returned error %u.\n",
					Driver.w.h,
					Driver.w.l,
					(WORD)(Request.Header.Status & 0x7F));
			}
		}
		else
		{
			fprintf(stderr, "Error loading driver at %04X:%04X: "
				"Block device drivers are not supported.\n",
				Driver.w.h,
				Driver.w.l);
		}

		/* Check if this .sys file has more drivers to load */
		if (DriverHeader->next_driver.w.l == 0xFFFF) break;
		Driver = DriverHeader->next_driver;
		DriverHeader = (device_t*)FAR_POINTER(Driver);
	}

Cleanup:
	if (Result != ERROR_SUCCESS)
	{
		/* It was not successful, cleanup the DOS memory */
		if (seg) msdos_mem_free(seg, false);
	}

	/* Unmap the file */
	if (Address != NULL) UnmapViewOfFile(Address);

	/* Close the file mapping object */
	if (FileMapping != NULL) CloseHandle(FileMapping);

	/* Close the file handle */
	if (FileHandle != NULL && FileHandle != INVALID_HANDLE_VALUE) CloseHandle(FileHandle);

	return Result;
}

// Add a driver to the device_t linked list
static VOID DosAddDriver(PAIR32 Driver)
{
	dos_info_t *dos_info = (dos_info_t *)(mem + DOS_INFO_TOP);
	device_t *LastDriver = (device_t *)&dos_info->nul_device;

	/* Find the last driver in the list */
	while (LastDriver->next_driver.w.l != 0xFFFF)
	{
		LastDriver = (device_t *)FAR_POINTER(LastDriver->next_driver);
	}

	/* Add the new driver to the list */
	LastDriver->next_driver = Driver;
	LastDriver = (device_t *)FAR_POINTER(Driver);
}

// Create a request structure and call the driver
static inline WORD DosDriverRequest(PAIR32 Driver, PAIR32 Buffer, PWORD Length, BYTE CommandCode)
{
	DOS_RW_REQUEST Request;
	Request.Header.RequestLength = sizeof(DOS_RW_REQUEST);
	Request.Header.CommandCode = CommandCode;
	Request.BufferPointer = Buffer;
	Request.Length = *Length;

	DosCallDriver(Driver, &Request.Header);

	*Length = Request.Length;
	return Request.Header.Status;
}

// Call a device driver using a request structure
static VOID DosCallDriver(PAIR32 Driver, DOS_REQUEST_HEADER *Request)
{
	device_t *DriverBlock = (device_t*)FAR_POINTER(Driver);
	sda_t *sda = (sda_t *)(mem + SDA_TOP);

	UINT16 tmp_AX = CPU_AX;
	UINT16 tmp_CX = CPU_CX;
	UINT16 tmp_DX = CPU_DX;
	UINT16 tmp_BX = CPU_BX;
	UINT16 tmp_BP = CPU_BP;
	UINT16 tmp_SI = CPU_SI;
	UINT16 tmp_DI = CPU_DI;
	UINT16 tmp_DS = CPU_DS;
	UINT16 tmp_ES = CPU_ES;

	// Copy the request structure to the sda
	memmove(&sda->Request, Request, Request->RequestLength);

	// Set ES:BX to the location of the request 
	CPU_LOAD_SREG(CPU_ES_INDEX, SDA_TOP >> 4);
	CPU_BX = offsetof(sda_t, Request);

	// Call the strategy routine, and then the interrupt routine
	RunCallback16(Driver.w.h, DriverBlock->strategy);
	RunCallback16(Driver.w.h, DriverBlock->interrupt);

	// Get the request structure from ES:BX
	memmove(Request, &sda->Request, Request->RequestLength);

	// Restore the registers
	CPU_AX = tmp_AX;
	CPU_CX = tmp_CX;
	CPU_DX = tmp_DX;
	CPU_BX = tmp_BX;
	CPU_BP = tmp_BP;
	CPU_SI = tmp_SI;
	CPU_DI = tmp_DI;
	CPU_LOAD_SREG(CPU_DS_INDEX, tmp_DS);
	CPU_LOAD_SREG(CPU_ES_INDEX, tmp_ES);
}

void RunCallback16(UINT16 segment, UINT16 offset)
{
	UINT16 tmp_cs = CPU_CS;
	UINT32 tmp_eip = CPU_EIP;

	// Set instruction pointer
	CPU_CALL_FAR(segment, offset);
	// Run cpu until routine is done
	while(!msdos_exit && !(tmp_cs == CPU_CS && tmp_eip == CPU_EIP)) {
		try {
			hardware_run_cpu();
		} catch(...) {
		}
	}
}

// Get the PAIR32 address of a device by name
PAIR32 dos_get_device(const char* name)
{
	dos_info_t *dos_info = (dos_info_t *)(mem + DOS_INFO_TOP);
	PAIR32 Driver = dos_info->nul_device.next_driver;
	device_t *DriverHeader;

	// Skip dummy devices, return 0
	if(_stricmp(name, "CLOCK$"  ) == 0 ||
	   _stricmp(name, "CONFIG$" ) == 0 ||
	   _stricmp(name, "EMMXXXX0") == 0 ||
	   _stricmp(name, "$IBMAFNT") == 0 ||
	   _stricmp(name, "$IBMADSP") == 0 ||
	   _stricmp(name, "$IBMAIAS") == 0 ||
	   _stricmp(name, "FP$ATOK6") == 0) {
		Driver.dw = 0;
		return(Driver);
	}

	if(strlen(name) <= MAX_DEVICE_NAME){
		// Search in the device_t linked list
		while (Driver.w.l != 0xFFFF)
		{
			DriverHeader = (device_t*)FAR_POINTER(Driver);
			// Compare both strings and consider space ' ' as string termination
			for(int i = 0; i < MAX_DEVICE_NAME; i++){
				char c1 = (name[i] == ' ') ? '\0' :
				          (name[i] >= 'a' && name[i] <= 'z') ? (name[i] - 'a') + 'A' : name[i];
				char c2 = (DriverHeader->dev_name[i] == ' ') ? '\0' :
				          (DriverHeader->dev_name[i] >= 'a' && DriverHeader->dev_name[i] <= 'z') ? (DriverHeader->dev_name[i] - 'a') + 'A' : DriverHeader->dev_name[i];
				if(c1 == '\0' && c2 == '\0' && i != 0){
					return(Driver);
				}
				if(c1 == '\0' || c2 == '\0' || c1 != c2){
					break;
				}
				if(i == MAX_DEVICE_NAME - 1){
					return(Driver);
				}
			}
			Driver = DriverHeader->next_driver;
		}
	}
	Driver.dw = 0;
	return(Driver);
}
