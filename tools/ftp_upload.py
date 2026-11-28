#!/usr/bin/env python3
"""Borra el log viejo y sube un PKG a la PS3 por FTP. Nunca falla el build."""
import ftplib
import os
import sys

HOST = "192.168.100.82"
PORT = 21
LOG_PATH = "/dev_hdd0/test_fixers_ps3.log"
DEST_DIR = "/dev_hdd0/packages"


def main():
    if len(sys.argv) != 2:
        print("[FTP] Uso: ftp_upload.py <archivo.pkg>")
        return
    pkg = sys.argv[1]
    if not os.path.isfile(pkg):
        print("[FTP] ERROR: no existe", pkg)
        return

    name = os.path.basename(pkg)
    try:
        ftp = ftplib.FTP()
        ftp.connect(HOST, PORT, timeout=5)
        ftp.login("anonymous", "anonymous")

        # Log nuevo para cada prueba: 550 = no existía, es normal.
        try:
            ftp.delete(LOG_PATH)
            print("[FTP] Log anterior borrado:", LOG_PATH)
        except ftplib.error_perm as exc:
            if "550" in str(exc):
                print("[FTP] Log anterior no existía (550), continuando")
            else:
                print("[FTP] Aviso al borrar log:", exc)

        ftp.cwd(DEST_DIR)
        with open(pkg, "rb") as fp:
            ftp.storbinary("STOR " + name, fp)
        ftp.quit()
        print("[FTP] OK: subido", name)
    except Exception as exc:
        print("[FTP] ERROR: PS3/HEN no responde o falló FTP:", exc)
        print("[FTP] Sube manualmente:", pkg)


if __name__ == "__main__":
    main()
