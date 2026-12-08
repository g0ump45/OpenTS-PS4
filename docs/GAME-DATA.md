# Game data, saves and USB logs

Insert a writable USB drive **before launching** the USB Logs Test. Put the complete legally obtained Tiberian Sun game data in this layout:

```text
USB root/
  opents-ps4/
    data/
      tibsun.mix
      local.mix
      [all other game data files and folders]
    logs/
      opents-ps4.log       (created automatically)
      previous-menu.log   (copied from internal storage if present)
      previous-boot.log   (copied from internal storage if present)
```

The data directory is `/mnt/usb0/opents-ps4/data` or `/mnt/usb1/opents-ps4/data` on the console. `tibsun.mix` and `local.mix` must be directly inside `data`, not inside another installation folder. Those two files identify a candidate folder; they are not the entire required game data. Original game files are not supplied with this project.

Alternatively, put the full data at **`/data/opents-ps4/data`** on internal storage. The engine checks internal data first, then USB0, USB1 and `/app0/data`.

Saves and settings stay at **`/data/opents-ps4/user`**. They are separate from game data and USB logs.

The new USB Logs Test prefers a writable USB0, then USB1, and appends application stdout, stderr and startup stages to `opents-ps4/logs/opents-ps4.log`. Standard output and error are unbuffered. The file is opened with synchronous writes where supported; stage markers are also flushed to storage. Existing reports are retained. If neither USB can be opened for writing, logging falls back to `/data/opents-ps4/user/menu.log`. Insert the USB before launch and leave it connected while the application runs; live USB insertion/removal is not supported.

This change requires the new build; Controls Test 0.4 cannot acquire USB logging automatically. It cannot capture PS4 system crash dumps or failures before the application logger runs, and it does not establish a fix for CE-34878-0. A missing report is possible. Close the application before removing the drive, then share the files from `opents-ps4/logs`.
