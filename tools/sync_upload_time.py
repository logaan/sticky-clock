import time
from datetime import datetime

import serial

Import('env')


def sync_upload_time(source, target, env):
    port = env.subst('$UPLOAD_PORT')
    deadline = time.monotonic() + 5
    with serial.Serial(port=None, baudrate=115200, timeout=0.15, write_timeout=1) as link:
        link.port = port
        link.dtr = link.rts = False
        link.open()
        confirmations = {}
        while time.monotonic() < deadline:
            stamp = datetime.now().strftime('%H:%M:%S')
            confirmations[f'SYNCED {stamp}'.encode('ascii')] = stamp
            link.write(f'TIME {stamp}\n'.encode('ascii'))
            for line in iter(link.readline, b''):
                confirmed = confirmations.get(line.strip())
                if confirmed:
                    print(f'Sticky clock set to host local time: {confirmed}')
                    return
                if time.monotonic() >= deadline:
                    break
    raise RuntimeError(f'Firmware uploaded, but the clock did not confirm time sync on {port}')


env.AddPostAction('upload', sync_upload_time)
