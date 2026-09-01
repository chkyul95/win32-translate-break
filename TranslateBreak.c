#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>

#include <stdlib.h>
#include <string.h>

#define IDC_EDIT_INPUT	101
#define IDC_EDIT_OUTPUT	102

wchar_t* FixBrokenKorean(const wchar_t* srcWStr) {
	if (!srcWStr || wcslen(srcWStr) == 0) return NULL;

	int byteLen = WideCharToMultiByte(949, 0, srcWStr, -1, NULL, 0, NULL, NULL);
	if (byteLen <= 0) return NULL;

	char* rawBytes = (char*)malloc(byteLen);
	if (!rawBytes) return NULL;
	WideCharToMultiByte(949, 0, srcWStr, -1, rawBytes, byteLen, NULL, NULL);

	int utf16Len = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, rawBytes, -1, NULL, 0);
	if (utf16Len <= 0) {
		free(rawBytes);
		return NULL;
	}

	wchar_t* resultWStr = (wchar_t*)malloc(sizeof(wchar_t) * utf16Len);
	if (resultWStr) {
		MultiByteToWideChar(CP_UTF8, 0, rawBytes, -1, resultWStr, utf16Len);
	}

	free(rawBytes);
	return resultWStr;
}

HWND hEditInput, hEditOutput;
HFONT hFont;

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) {
	switch (message) {
		case WM_CREATE: {
			hFont = CreateFontW(18, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
				DEFAULT_CHARSET, OUT_OUTLINE_PRECIS,
				CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
				VARIABLE_PITCH | FF_SWISS, L"맑은 고딕");
			hEditInput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
				WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL,
				10, 10, 600, 200, hWnd, (HMENU)IDC_EDIT_INPUT, NULL, NULL);
			hEditOutput = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
				WS_CHILD | WS_VISIBLE | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL,
				10, 220, 600, 200, hWnd, (HMENU)IDC_EDIT_OUTPUT, NULL, NULL);
			
			SendMessageW(hEditInput, WM_SETFONT, (WPARAM)hFont, MAKELPARAM(TRUE, 0));
			SendMessageW(hEditOutput, WM_SETFONT, (WPARAM)hFont, MAKELPARAM(TRUE, 0));
			break;
		}
		case WM_COMMAND: {
			int wmId = LOWORD(wParam);
			switch (wmId) {
				case IDC_EDIT_INPUT:
					if (HIWORD(wParam) == EN_CHANGE) {
						int length = GetWindowTextLengthW(hEditInput);
						if (length == 0) {
							SetWindowTextW(hEditOutput, L"");
							break;
						}

						wchar_t* inBuf = (wchar_t*)malloc(sizeof(wchar_t) * (length + 1));
						if (inBuf) {
							GetWindowTextW(hEditInput, inBuf, length + 1);
							wchar_t* fixedStr = FixBrokenKorean(inBuf);
							if (fixedStr) {
								SetWindowTextW(hEditOutput, fixedStr);
								free(fixedStr);
							} else {
								SetWindowTextW(hEditOutput, L"[변환 실패: UTF-8 바이트 시퀀스가 아닙니다]");
							}
							free(inBuf);
						}
					}
					break;
			}
			break;
		}
		case WM_SIZE: {
			int width = LOWORD(lParam);
			int height = HIWORD(lParam);
			int margin = 10;
			int editHeight = (height - (margin * 3 )) / 2;

			if (editHeight > 0) {
				MoveWindow(hEditInput, margin, margin, width - (margin * 2), editHeight, TRUE);
				MoveWindow(hEditOutput, margin, margin * 2 + editHeight, width - (margin * 2), editHeight, TRUE);
			}
			break;
		}
		case WM_GETMINMAXINFO: {
			LPMINMAXINFO lpMMI = (LPMINMAXINFO)lParam;
			lpMMI->ptMinTrackSize.x = 400;
			lpMMI->ptMinTrackSize.y = 300;
			break;
		}
		case WM_DESTROY:
			DeleteObject(hFont);
			PostQuitMessage(0);
			break;
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
	}
	return 0;
}

int wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow) {
	LPCWSTR szClassName = L"MyWindowClass";
	
	WNDCLASSW wc = { 0 };
	wc.lpfnWndProc = WndProc;
	wc.hInstance = hInstance;
	wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wc.lpszClassName = szClassName;

	if (!RegisterClassW(&wc)) {
		return 0;
	}

	HWND hWnd = CreateWindowExW(0, szClassName, L"뷁어 번역기", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT, 640, 480, NULL, NULL, hInstance, NULL);

	if (hWnd == NULL) {
		return 0;
	}

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);

	MSG msg;
	while (GetMessage(&msg, NULL, 0, 0)) {
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}

	return (int)msg.wParam;
}
