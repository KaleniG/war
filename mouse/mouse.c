/* Loaded into the game by start.exe. The file of the game is not changed, only its copy in memory.
 *
 * In games made with Click & Create (1996), an object can be moved by the mouse: here, it is what
 * you aim with. The engine holds the real mouse in the middle of the screen and moves the object by
 * as much as the mouse moves away from there. With a mouse that only knows places, as in a virtual
 * machine or on a tablet, nothing moves at all. This puts the object where the mouse is instead.
 *
 * The functions of the engine are found by what is in them. If they aren't there, nothing is
 * changed. */
#include <windows.h>

/* What the engine knows about an object: its place in the level */
#define X(object) (*(short *)((object) + 0x3e))
#define Y(object) (*(short *)((object) + 0x42))

/* Places in the engine's memory: its window, which part of the level that shows, and how far the
 * mouse has moved */
static HWND *window;
static short *level_x, *level_y;
static int *moved_x, *moved_y;

__attribute__((used)) void *engine_move; /* adds the last two to the object's place */

__attribute__((used)) void aim(char *object) {
  POINT mouse;
  if (!GetCursorPos(&mouse) || !ScreenToClient(*window, &mouse)) return;
  *moved_x = mouse.x + *level_x - X(object);
  *moved_y = mouse.y + *level_y - Y(object);
}

/* The engine has the object in esi, and wants its other numbers back as they were */
void move(void);
__asm__("_move:\n pushal\n pushl %esi\n call _aim\n addl $4, %esp\n popal\n jmp *_engine_move\n");

/* Nobody holds the mouse in the middle any more */
static BOOL WINAPI leave_mouse(int x, int y) { (void)x; (void)y; return TRUE; }

/* The title and the frame of the game's window are not to be seen anyway. With them, it is larger than
 * the screen, so the engine cuts something off, and the picture is not where Windows thinks. So the
 * window gets exactly the size of the picture, which is a window inside of it. Some games have no
 * frame and fill the screen; they stay as they are. */
static BOOL WINAPI place(HWND which, HWND after, int x, int y, int width, int height, UINT how) {
  static HWND framed;
  char kind[32] = "";
  HWND around = GetParent(which);
  LONG style = GetWindowLongA(around, GWL_STYLE);
  GetClassNameA(which, kind, sizeof kind);
  if (style & WS_THICKFRAME) framed = around;
  if (!strcmp(kind, "CncEditClassTh") && around && around == framed && !(how & SWP_NOSIZE)) {
    SetWindowLongA(around, GWL_STYLE, style & ~(WS_CAPTION | WS_THICKFRAME | WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX));
    SetWindowPos(around, NULL, (GetSystemMetrics(SM_CXSCREEN) - width) / 2, (GetSystemMetrics(SM_CYSCREEN) - height) / 2, width, height,
                 SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    x = y = 0;
  }
  return SetWindowPos(which, after, x, y, width, height, how);
}

static void put(void *place, void *value) {
  DWORD before;
  if (!VirtualProtect(place, sizeof value, PAGE_EXECUTE_READWRITE, &before)) return;
  memcpy(place, &value, sizeof value);
  VirtualProtect(place, sizeof value, before, &before);
}

static IMAGE_NT_HEADERS *head(char *program) { return (void *)(program + ((IMAGE_DOS_HEADER *)program)->e_lfanew); }

/* Have the program call something of ours instead of a function of Windows */
static void instead(char *program, const char *name, void *ours) {
  void *theirs = (void *)GetProcAddress(GetModuleHandleA("user32.dll"), name);
  IMAGE_IMPORT_DESCRIPTOR *library = (void *)(program + head(program)->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress);
  for (; library->Name; library++)
    for (IMAGE_THUNK_DATA *call = (void *)(program + library->FirstThunk); call->u1.Function; call++)
      if ((void *)call->u1.Function == theirs) put(&call->u1.Function, ours);
}

/* The only place in the program with these bytes; "?" stands for any byte */
static char *find(char *program, const char *bytes, int length) {
  IMAGE_SECTION_HEADER *part = IMAGE_FIRST_SECTION(head(program));
  char *found = NULL;
  for (int n = head(program)->FileHeader.NumberOfSections; n > 0; n--, part++) {
    /* such an old program doesn't always say how large its parts are in memory */
    DWORD size = part->Misc.VirtualSize ? part->Misc.VirtualSize : part->SizeOfRawData;
    for (char *at = program + part->VirtualAddress, *to = at + size - length; at < to; at++) {
      int i = 0;
      while (i < length && (bytes[i] == '?' || at[i] == bytes[i])) i++;
      if (i < length) continue;
      if (found) return NULL;
      found = at;
    }
  }
  return found;
}
#define FIND(program, bytes) find(program, bytes, sizeof bytes - 1)
#define ADDRESS(place) (*(void **)(place))

BOOL WINAPI DllMain(HINSTANCE self, DWORD why, void *unused) {
  (void)self; (void)unused;
  if (why != DLL_PROCESS_ATTACH) return TRUE;
  char *program = (char *)GetModuleHandleA(NULL);
  /* moves an object with the mouse: ... movsx ecx, [esi+0x3e]; add ecx, [moved_x]; cmp cx, [esi+0xf6] */
  char *moves = FIND(program, "\x66\xf7\x86\xde\0\0\0\xff\xff\x0f\x85??\0\0\x0f\xb7\x86\xa8\0\0\0\xf6\x80????\xff\x0f\x84??\0\0\x0f\xbf\x4e\x3e\x03\x0d????\x66\x3b\x8e\xf6\0\0\0");
  /* where the mouse is in the level: GetCursorPos, ScreenToClient, and the part of the level */
  char *mouse = FIND(program, "\x55\x8b\xec\x83\xc4\xd8\x68????\xe8????\x68????\xff\x35????\xe8????\x66\xf7\x05??????\x74\x0b\x66\xf7\x05??????\x75\x26\x0f\xbf\x05????\x03\x05????\xa3????\x0f\xbf\x05????\x03\x05????\xa3????\xc9\xc3");
  if (!moves || !mouse) return TRUE;
  /* where the engine notes that this function moves the object: mov [esi+0xa0], moves */
  char note[] = "\xc7\x86\xa0\0\0\0....";
  memcpy(note + 6, &moves, 4);
  char *noted = find(program, note, 10);
  if (!noted) return TRUE;
  engine_move = moves;
  window = ADDRESS(mouse + 23);
  level_x = ADDRESS(mouse + 57);
  moved_x = ADDRESS(mouse + 68);
  level_y = ADDRESS(mouse + 75);
  moved_y = ADDRESS(mouse + 86);
  put(noted + 6, (void *)move);
  instead(program, "SetCursorPos", (void *)leave_mouse);
  instead(program, "SetWindowPos", (void *)place);
  return TRUE;
}
