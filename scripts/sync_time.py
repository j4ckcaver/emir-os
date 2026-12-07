"""PlatformIO target: sync the device RTC with the computer's local time."""
from datetime import datetime
import time

Import("env")

def sync_time(source, target, env):
    import serial

    try:
        env.AutodetectUploadPort()
        port = env.subst("$UPLOAD_PORT")
        if not port or port == "$UPLOAD_PORT":
            raise RuntimeError("No serial port detected. Use --upload-port COMx.")
        print("Synchronizing RTC on " + port)
        with serial.Serial(port=None, baudrate=115200, timeout=0.25, write_timeout=2) as link:
            link.port = port
            link.dtr = False
            link.rts = False
            link.open()
            time.sleep(1.5)
            link.reset_input_buffer()
            for attempt in range(3):
                stamp = datetime.now().strftime("%Y-%m-%d %H:%M:%S")
                link.write(("TIME " + stamp + "\n").encode("ascii"))
                link.flush()
                deadline = time.monotonic() + 2
                received = bytearray()
                while time.monotonic() < deadline:
                    received.extend(link.read(128))
                    if b"RTC updated (local time)" in received:
                        print("RTC updated: " + stamp)
                        return 0
            raise RuntimeError("Device did not acknowledge TIME. Check firmware and port.")
    except (OSError, serial.SerialException, RuntimeError) as exc:
        print("Time sync failed: " + str(exc))
        return 1

env.AddCustomTarget(
    name="sync-time",
    dependencies=None,
    actions=[sync_time],
    title="Sync time",
    description="Set the device RTC to the computer's current local date and time",
)
