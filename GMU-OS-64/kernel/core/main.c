#include <stdint.h>
#include <stddef.h>
#include <gmu/framebuffer.h>
#include <gmu/draw.h>
#include <gmu/desktop.h>
#include <gmu/font.h>
#include <gmu/shell.h>
#include <gmu/ps2.h>
#include <gmu/fs.h>
#include <gmu/app.h>
#include <gmu/file_manager.h>
#include <gmu/editor.h>
#include <gmu/idt.h>
#include <gmu/shooter.h>
#include <gmu/speaker.h>
#include <gmu/timer.h>
#include <gmu/piano.h>
#include <gmu/cpumon.h>
#include <gmu/cursor.h>
#include "../../boot/limine-src/limine-protocol/include/limine.h"

__attribute__((used, section(".limine_requests_start_marker")))
static volatile uint64_t requests_start[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests")))
static volatile uint64_t base_revision[] = LIMINE_BASE_REVISION(3);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_end_marker")))
static volatile uint64_t requests_end[] = LIMINE_REQUESTS_END_MARKER;

static void outb(uint16_t port, uint8_t value) {
    __asm__ volatile ("outb %0, %1" :: "a"(value), "Nd"(port));
}

static uint8_t inb(uint16_t port) {
    uint8_t value;
    __asm__ volatile ("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}

static void serial_init(void) {
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x80);
    outb(0x3F8, 0x01);
    outb(0x3F9, 0x00);
    outb(0x3FB, 0x03);
    outb(0x3FA, 0xC7);
    outb(0x3FC, 0x0B);
}

static void serial_print(const char *s) {
    while (*s) {
        while (!(inb(0x3FD) & 0x20)) {}
        outb(0x3F8, (uint8_t)*s++);
    }
}

static void halt(void) {
    for (;;) __asm__ volatile ("cli; hlt");
}

static bool filesystem_self_test(void) {
    static const char message[] = "GMU OS 64 filesystem test";
    char buffer[sizeof(message)];

    if (!gmu_fs_init())
        return false;

    int32_t dir = gmu_fs_create(
        GMU_FS_ROOT_ID, "TEST", GMU_FS_DIRECTORY
    );

    if (dir < 0)
        return false;

    int32_t file = gmu_fs_create(
        (uint16_t)dir, "HELLO.TXT", GMU_FS_FILE
    );

    if (file < 0)
        return false;

    if (!gmu_fs_write(
        (uint16_t)file, message, sizeof(message)
    ))
        return false;

    uint32_t bytes = gmu_fs_read(
        (uint16_t)file, buffer, 0, sizeof(buffer)
    );

    if (bytes != sizeof(message))
        return false;

    for (uint32_t i = 0; i < sizeof(message); i++) {
        if (buffer[i] != message[i])
            return false;
    }

    if (!gmu_fs_rename((uint16_t)file, "RENAMED.TXT"))
        return false;

    if (!gmu_fs_delete((uint16_t)file))
        return false;

    if (!gmu_fs_delete((uint16_t)dir))
        return false;

    return gmu_fs_count(GMU_FS_ROOT_ID) == 0;
}

static void create_demo_file(uint16_t parent, const char *name,
                             const char *content, uint32_t len) {
    int32_t id = gmu_fs_create(parent, name, GMU_FS_FILE);
    if (id >= 0 && len > 0) {
        gmu_fs_write((uint16_t)id, content, len);
    }
}

static void filesystem_load_demo_data(void) {
    static const char readme[] =
        "Welcome to GMU OS 64 (UEFI Long Mode Edition)!\n"
        "Press [1] File Explorer, [2] Text Editor, [3] CPU Monitor,\n"
        "[4] Cursor Options, [5] System Info, [6] Shell, [7] Piano, [8] GMU Strike.\n"
        "Click inside the QEMU window to use the mouse cursor (Ctrl+Alt+G releases).";

    static const char notes[] =
        "GMU OS 64 Scratchpad Notes\n"
        "--------------------------\n"
        "You can type anywhere here and save with Ctrl+S or F2.\n"
        "Files live in RAM storage and can be opened from File Manager or Shell.";

    static const char project_desc[] =
        "GMU OS 64 - UE25CS2304 Operating System with Practice (PBL)\n"
        "Student Developer : Mahi Jadhav\n"
        "USN               : U25E01CC022\n"
        "Section           : CSE-CC\n"
        "University        : GM University, Davanagere (2025-26)";

    static const char welcome[] =
        "Hello Mahi!\n"
        "This folder stores your Documents inside the GMU OS 64 RAM filesystem.\n"
        "Try opening README.TXT, NOTES.TXT, or creating your own file!";

    static const char guide[] =
        "GMU OS 64 ARCHITECTURE OVERVIEW:\n"
        "- Bootloader : Limine UEFI x86-64 Protocol\n"
        "- Graphics   : 32-bpp Linear Framebuffer Compositor\n"
        "- Input      : Polling i8042 PS/2 Keyboard & Mouse Driver\n"
        "- Audio      : 8254 PIT Channel 2 + Port 61h Synthesizer";

    static const char strike_doc[] =
        "GMU STRIKE (ARCADE SPACE SHOOTER)\n"
        "Launch from Desktop icon [8] or run STRIKE in MS-DOS Shell.\n"
        "Controls:\n"
        "  Left / Right Arrow (or A / D) : Move Ship\n"
        "  Space (or Up Arrow / W)       : Fire Laser\n"
        "  ESC                           : Return to Desktop";

    static const char controls_doc[] =
        "DESKTOP & SHELL SHORTCUTS:\n"
        "[S] Start Menu | [R] Restart System | [X] Shut Down\n"
        "In File Explorer: Press ENTER or double-click any file to view/edit.";

    int32_t documents = gmu_fs_create(
        GMU_FS_ROOT_ID, "Documents", GMU_FS_DIRECTORY
    );

    int32_t games = gmu_fs_create(
        GMU_FS_ROOT_ID, "Games", GMU_FS_DIRECTORY
    );

    create_demo_file(GMU_FS_ROOT_ID, "README.TXT", readme, sizeof(readme) - 1);
    create_demo_file(GMU_FS_ROOT_ID, "NOTES.TXT", notes, sizeof(notes) - 1);
    create_demo_file(GMU_FS_ROOT_ID, "PROJECT.TXT", project_desc, sizeof(project_desc) - 1);

    if (documents >= 0) {
        create_demo_file((uint16_t)documents, "WELCOME.TXT", welcome, sizeof(welcome) - 1);
        create_demo_file((uint16_t)documents, "PBL_GUIDE.TXT", guide, sizeof(guide) - 1);
    }

    if (games >= 0) {
        create_demo_file((uint16_t)games, "STRIKE.TXT", strike_doc, sizeof(strike_doc) - 1);
        create_demo_file((uint16_t)games, "CONTROLS.TXT", controls_doc, sizeof(controls_doc) - 1);
    }
}

void _start(void) {
    serial_init();
    serial_print("\r\nGMU OS 64: kernel entry reached\r\n");

    gmu_idt_init();
    serial_print("IDT: initialized\r\n");

    gmu_timer_init();
    serial_print("Timer: initialized\r\n");

    if (!LIMINE_BASE_REVISION_SUPPORTED(base_revision)) {
        serial_print("ERROR: Limine base revision unsupported\r\n");
        halt();
    }

    serial_print("Limine protocol: OK\r\n");

    if (!filesystem_self_test()) {
        serial_print("ERROR: RAM filesystem self-test failed\r\n");
        halt();
    }

    serial_print("RAM filesystem: SELF-TEST PASSED\r\n");
    filesystem_load_demo_data();
    serial_print("RAM filesystem: DEMO DATA LOADED\r\n");

    gmu_app_manager_init();
    gmu_file_manager_register();
    gmu_editor_register();
    gmu_shooter_register();
    gmu_piano_register();
    gmu_cpumon_register();
    gmu_cursor_options_register();
    serial_print("Application manager: initialized\r\n");

    if (!framebuffer_request.response ||
        framebuffer_request.response->framebuffer_count == 0) {
        serial_print("ERROR: Framebuffer unavailable\r\n");
        halt();
    }

    struct limine_framebuffer *fb =
        framebuffer_request.response->framebuffers[0];

    if (!fb || !fb->address || fb->bpp != 32) {
        serial_print("ERROR: Unsupported framebuffer\r\n");
        halt();
    }

    serial_print("Framebuffer: OK\r\n");

    gmu_framebuffer_t fb_state = {0};

    if (!gmu_fb_init(&fb_state, fb->address,
                     fb->width, fb->height,
                     fb->pitch, fb->bpp)) {
        serial_print("ERROR: Framebuffer driver initialization failed\r\n");
        halt();
    }

    serial_print("GMU framebuffer driver: initialized\r\n");

    gmu_ps2_init();
    serial_print("PS/2 keyboard and mouse initialized\r\n");

    /* Startup Audio Chime on 8254 PC Speaker */
    gmu_speaker_beep(523, 60);

    serial_print("GMU OS 64: starting interactive desktop\r\n");
    gmu_desktop_run(&fb_state);

    halt();
}
