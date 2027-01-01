/* Starts the game with mouse.dll loaded into it, and waits until it is closed.
 *
 *   start.exe PROGRAM.EXE      (mouse.dll has to be in the folder of start.exe) */
#include <windows.h>

int main(int argc, char **argv) {
  char library[MAX_PATH], *name;
  STARTUPINFOA how = {.cb = sizeof how};
  PROCESS_INFORMATION game;
  if (argc != 2) return 2;
  if (!GetModuleFileNameA(NULL, library, sizeof library - 16) || !(name = strrchr(library, '\\'))) return 1;
  strcpy(name + 1, "mouse.dll");
  if (!CreateProcessA(argv[1], NULL, NULL, NULL, FALSE, CREATE_SUSPENDED, NULL, NULL, &how, &game)) return 1;
  /* The usual way: a thread in the game that only loads the library, before the game itself runs */
  void *there = VirtualAllocEx(game.hProcess, NULL, sizeof library, MEM_COMMIT, PAGE_READWRITE);
  HANDLE thread = NULL;
  if (there && WriteProcessMemory(game.hProcess, there, library, strlen(library) + 1, NULL))
    thread = CreateRemoteThread(game.hProcess, NULL, 0, (LPTHREAD_START_ROUTINE)(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "LoadLibraryA"), there, 0, NULL);
  if (thread) WaitForSingleObject(thread, 10000);
  ResumeThread(game.hThread); /* also if that didn't work: then the game is as it always was */
  WaitForSingleObject(game.hProcess, INFINITE);
  return 0;
}
