"""Offline x64 MS ABI build with GCC and GNU binutils, no Windows SDK or CRT."""
import pathlib, subprocess, tempfile, sys
from coff import convert
from imports import build
SRC=pathlib.Path(__file__).resolve().parent
OUT=pathlib.Path(sys.argv[1]).resolve() if len(sys.argv)>1 else SRC.parent/'MabiProCooking.exe'
def run(*args):subprocess.run(args,check=True)
libs={
 'KERNEL32.dll':'ExitProcess GetModuleHandleA CreateThread CloseHandle GetModuleFileNameW GetCommandLineW LocalFree GetCurrentProcessId GetLastError CreateFileW ReadFile WriteFile FlushFileBuffers DeleteFileW CopyFileW CreateProcessW OpenProcess WaitForSingleObject ReplaceFileW MoveFileExW GetFileAttributesW',
 'USER32.dll':'AdjustWindowRectEx BeginPaint CreateWindowExA DefWindowProcA DestroyWindow DispatchMessageA DrawTextA EnableWindow EndPaint FillRect GetClientRect GetCursorPos GetMessageA GetSystemMetrics GetWindowLongPtrA GetWindowRect GetWindowTextA InvalidateRect LoadCursorA MessageBoxA PostQuitMessage PostMessageA RegisterClassA ReleaseCapture SendMessageA SetCapture SetTimer KillTimer SetLayeredWindowAttributes SetProcessDPIAware SetWindowLongPtrA SetWindowPos SetWindowTextA ShowWindow TranslateMessage UpdateWindow',
 'SHELL32.dll':'CommandLineToArgvW',
 'WINHTTP.dll':'WinHttpOpen WinHttpSetTimeouts WinHttpConnect WinHttpOpenRequest WinHttpSetOption WinHttpSendRequest WinHttpReceiveResponse WinHttpQueryHeaders WinHttpReadData WinHttpCloseHandle',
 'GDI32.dll':'CreateFontA CreateSolidBrush DeleteObject GetStockObject GetTextExtentPoint32A SelectObject SetBkMode SetBkColor SetTextColor',
}
run(sys.executable,str(SRC/"generate_recipes.py"))
with tempfile.TemporaryDirectory() as d:
    p=pathlib.Path(d)
    run('gcc','-mabi=ms','-fshort-wchar','-fpie','-ffreestanding','-fno-builtin','-fno-stack-protector','-fno-asynchronous-unwind-tables','-fno-jump-tables','-fno-tree-loop-distribute-patterns','-Os','-Wall','-Wextra','-Werror','-c',str(SRC/'ruler.c'),'-o',str(p/'ruler.o'))
    convert(str(p/'ruler.o'),str(p/'ruler.obj'))
    run('objcopy','--remove-section=.comment','--remove-section=.note.GNU-stack',str(p/'ruler.obj'))
    build({k:v.split() for k,v in libs.items()},p/'imports.obj')
    run('ld','-mi386pep','--subsystem','windows:6.0','-e','entry','--dynamicbase','--high-entropy-va','--nxcompat','--enable-reloc-section','--disable-runtime-pseudo-reloc','--no-insert-timestamp','-Map',str(OUT)+'.map','-o',str(OUT),str(p/'ruler.obj'),str(p/'imports.obj'))
    run('objdump','-p',str(OUT))
