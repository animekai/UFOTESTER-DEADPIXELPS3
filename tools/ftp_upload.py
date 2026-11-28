#!/usr/bin/env python3
"""Borra el log viejo, limpia PKGs anteriores y sube el nuevo a la PS3 por FTP.

Nunca falla el build: si el HEN no responde, solo avisa y deja el PKG en out/.
"""
import ftplib
import os
import sys

HOST = "192.168.100.82"
PORT = 21
LOG_PATH = "/dev_hdd0/test_fixers_ps3.log"
DEST_DIR = "/dev_hdd0/packages"


def list_pkgs(ftp):
    """Devuelve los .pkg del directorio actual (NLST con fallback a LIST)."""
    names = []
    try:
        names = ftp.nlst()
    except Exception:
        lines = []
        try:
            ftp.retrlines("LIST", lines.append)
        except Exception:
            return []
        for line in lines:
            parts = line.split(None, 4)
            if len(parts) >= 5:
                names.append(parts[-1])
    return [os.path.basename(n) for n in names if n.lower().endswith(".pkg")]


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

        # Ver qué versiones había antes de subir. Se borran DESPUÉS del upload
        # para no dejar la PS3 sin ningún PKG si falla la transferencia.
        # Solo versiones anteriores de este mismo proyecto; no tocar otros homebrew.
        prefix = name.split("_v")[0] + "_"
        old_pkgs = [n for n in list_pkgs(ftp) if n != name and n.startswith(prefix)]
        if old_pkgs:
            print("[FTP] PKGs anteriores detectados:", ", ".join(old_pkgs))

        with open(pkg, "rb") as fp:
            ftp.storbinary("STOR " + name, fp)
        print("[FTP] OK: subido", name)

        for old in old_pkgs:
            try:
                ftp.delete(old)
                print("[FTP] PKG anterior eliminado:", old)
            except Exception as exc:
                print("[FTP] Aviso al eliminar", old + ":", exc)

        ftp.quit()
    except Exception as exc:
        print("[FTP] ERROR: PS3/HEN no responde o falló FTP:", exc)
        print("[FTP] Sube manualmente:", pkg)


if __name__ == "__main__":
    main()
