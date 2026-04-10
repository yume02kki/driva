"""
Companion app for the `vive_x_offset` SteamVR driver.

The driver hooks `IVRServerDriverHost::TrackedDevicePoseUpdated` from
inside vrserver and applies a +5 m X offset to every real Vive tracker
pose before vrserver sees it. This app is just the on/off switch — a
single button that flips one byte in a shared-memory region the driver
already mapped.

No openvr dependency. Tk only.

Layout MUST match driver/src/shared_state.h:
    uint32 magic
    uint32 enabled
    uint32 version
    uint32 _pad
"""

import mmap
import struct
import sys
import tkinter as tk

SHARED_NAME = "ViveXOffsetSharedV1"
MAGIC       = 0x564F4658   # 'VXOF'

HEADER_FMT  = "<IIII"
HEADER_SIZE = struct.calcsize(HEADER_FMT)
assert HEADER_SIZE == 16, HEADER_SIZE


class SharedRegion:
    """Open the same named mapping the driver creates inside vrserver."""

    def __init__(self):
        if sys.platform != "win32":
            raise RuntimeError("This driver is Windows-only (MinHook).")
        # tagname matches CreateFileMappingA(name=...) on the driver side.
        # Whoever starts first creates; the other side just attaches.
        self.mm = mmap.mmap(-1, HEADER_SIZE, tagname=SHARED_NAME)

    def write(self, enabled: bool):
        self.mm.seek(0)
        self.mm.write(struct.pack(HEADER_FMT, MAGIC, 1 if enabled else 0, 1, 0))

    def close(self):
        try:
            self.mm.close()
        except Exception:
            pass


class App:
    def __init__(self, root):
        self.root = root
        root.title("Vive X+5")
        root.geometry("300x160")
        root.resizable(False, False)

        self.enabled = False

        try:
            self.region = SharedRegion()
        except Exception as e:
            self.region = None
            tk.Label(root, text=f"shared memory error:\n{e}",
                     fg="red", font=("Helvetica", 10)).pack(pady=20)
            return

        # Make sure the driver sees a sane header on startup.
        self.region.write(False)

        self.button = tk.Button(
            root,
            text="OFF",
            width=10, height=2,
            bg="#aa3333", fg="white",
            font=("Helvetica", 14, "bold"),
            command=self.toggle,
        )
        self.button.pack(pady=20)

        tk.Label(
            root,
            text="Adds +5 m to X for every real Vive tracker.\n"
                 "Driver hook intercepts vrserver pose updates.",
            font=("Helvetica", 9),
            fg="#555",
            justify="center",
        ).pack()

        root.protocol("WM_DELETE_WINDOW", self.on_close)

    def toggle(self):
        self.enabled = not self.enabled
        if self.enabled:
            self.button.config(text="ON",  bg="#33aa33")
        else:
            self.button.config(text="OFF", bg="#aa3333")
        self.region.write(self.enabled)

    def on_close(self):
        if self.region is not None:
            try:
                self.region.write(False)
            except Exception:
                pass
            self.region.close()
        self.root.destroy()


def main():
    root = tk.Tk()
    App(root)
    root.mainloop()


if __name__ == "__main__":
    main()
