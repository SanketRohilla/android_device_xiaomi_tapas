#!/usr/bin/env python3
"""
SPDX-FileCopyrightText: 2026 TeamRemixReborn
SPDX-License-Identifier: Apache-2.0

Patches unflagged Context.registerReceiver(...) calls inside prebuilt
targetSdk >= 34 QTI APKs to pass Context.RECEIVER_EXPORTED (0x2), and stubs
out HyperOS android.telephony.TelephonyBaseUtilsStub.isMiuiRom() calls in
ims.apk so QTI IMS runs cleanly on AOSP frameworks.
"""

import os
import re
import shutil
import subprocess
import sys
import tempfile
import zipfile

HELPER_SMALI = """\
.class public Lcom/qualcomm/compat/CompatReceiverHelper;
.super Ljava/lang/Object;

.method public static registerReceiver(Landroid/content/Context;Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)Landroid/content/Intent;
    .locals 1
    const/4 v0, 0x2
    invoke-virtual {p0, p1, p2, v0}, Landroid/content/Context;->registerReceiver(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;I)Landroid/content/Intent;
    move-result-object v0
    return-object v0
.end method

.method public static registerReceiver(Landroid/content/Context;Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;Ljava/lang/String;Landroid/os/Handler;)Landroid/content/Intent;
    .locals 6
    const/4 v5, 0x2
    move-object v0, p0
    move-object v1, p1
    move-object v2, p2
    move-object v3, p3
    move-object v4, p4
    invoke-virtual/range {v0 .. v5}, Landroid/content/Context;->registerReceiver(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;Ljava/lang/String;Landroid/os/Handler;I)Landroid/content/Intent;
    move-result-object v0
    return-object v0
.end method

.method public static isMiuiRom()Z
    .locals 1
    const/4 v0, 0x0
    return v0
.end method
"""

SIG2 = "Landroid/content/Context;->registerReceiver(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)Landroid/content/Intent;"
SIG4 = "Landroid/content/Context;->registerReceiver(Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;Ljava/lang/String;Landroid/os/Handler;)Landroid/content/Intent;"
REP2 = "Lcom/qualcomm/compat/CompatReceiverHelper;->registerReceiver(Landroid/content/Context;Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;)Landroid/content/Intent;"
REP4 = "Lcom/qualcomm/compat/CompatReceiverHelper;->registerReceiver(Landroid/content/Context;Landroid/content/BroadcastReceiver;Landroid/content/IntentFilter;Ljava/lang/String;Landroid/os/Handler;)Landroid/content/Intent;"
MIUI_STUB = "Landroid/telephony/TelephonyBaseUtilsStub;->isMiuiRom()Z"
MIUI_REP = "Lcom/qualcomm/compat/CompatReceiverHelper;->isMiuiRom()Z"


def patch_apk(apk_path: str, baksmali_jar: str, smali_jar: str) -> None:
    tmp = tempfile.mkdtemp(prefix="apk_patch_")
    try:
        dex_names = []
        with zipfile.ZipFile(apk_path, "r") as zin:
            for info in zin.infolist():
                if re.fullmatch(r"classes\d*\.dex", info.filename):
                    dex_names.append(info.filename)
                    zin.extract(info, tmp)

        patched_dexes = {}
        helper_added = False
        total_replacements = 0

        for dex in sorted(dex_names):
            dex_path = os.path.join(tmp, dex)
            smali_dir = os.path.join(tmp, f"smali_{dex}")
            subprocess.run(["java", "-jar", baksmali_jar, "d", dex_path, "-o", smali_dir], check=True)

            dex_hits = 0
            for root, _, files in os.walk(smali_dir):
                for fn in files:
                    if not fn.endswith(".smali"):
                        continue
                    fpath = os.path.join(root, fn)
                    with open(fpath, "r", encoding="utf-8") as f:
                        src = f.read()
                    if "->registerReceiver(" not in src and MIUI_STUB not in src:
                        continue
                    new_src = src
                    for sig, rep in ((SIG2, REP2), (SIG4, REP4)):
                        p1 = re.compile(r"invoke-virtual (\{[^}]+\}), " + re.escape(sig))
                        new_src, c1 = p1.subn(r"invoke-static \1, " + rep, new_src)
                        p2 = re.compile(r"invoke-virtual/range (\{[^}]+\}), " + re.escape(sig))
                        new_src, c2 = p2.subn(r"invoke-static/range \1, " + rep, new_src)
                        dex_hits += c1 + c2
                    if MIUI_STUB in new_src:
                        c3 = new_src.count(MIUI_STUB)
                        new_src = new_src.replace(MIUI_STUB, MIUI_REP)
                        dex_hits += c3
                    if new_src != src:
                        with open(fpath, "w", encoding="utf-8") as f:
                            f.write(new_src)

            helper_path = os.path.join(smali_dir, "com", "qualcomm", "compat", "CompatReceiverHelper.smali")
            if dex == "classes.dex" and os.path.exists(helper_path):
                with open(helper_path, "r", encoding="utf-8") as f:
                    if f.read() != HELPER_SMALI:
                        with open(helper_path, "w", encoding="utf-8") as fw:
                            fw.write(HELPER_SMALI)
                        dex_hits += 1
                        helper_added = True

            if dex_hits > 0:
                if dex == "classes.dex" and not helper_added:
                    os.makedirs(os.path.dirname(helper_path), exist_ok=True)
                    with open(helper_path, "w", encoding="utf-8") as f:
                        f.write(HELPER_SMALI)
                    helper_added = True
                new_dex = os.path.join(tmp, f"new_{dex}")
                subprocess.run(["java", "-jar", smali_jar, "a", "--api", "34", smali_dir, "-o", new_dex], check=True)
                patched_dexes[dex] = new_dex
                total_replacements += dex_hits

        if total_replacements == 0:
            print(f"{apk_path}: 0 replacements needed")
            return

        out_apk = os.path.join(tmp, "patched.apk")
        with zipfile.ZipFile(apk_path, "r") as zin, zipfile.ZipFile(out_apk, "w") as zout:
            for info in zin.infolist():
                if info.filename in patched_dexes:
                    new_info = zipfile.ZipInfo(info.filename, date_time=info.date_time)
                    new_info.compress_type = zipfile.ZIP_STORED
                    with open(patched_dexes[info.filename], "rb") as f:
                        zout.writestr(new_info, f.read())
                else:
                    new_info = zipfile.ZipInfo(info.filename, date_time=info.date_time)
                    new_info.compress_type = info.compress_type
                    new_info.external_attr = info.external_attr
                    zout.writestr(new_info, zin.read(info.filename))

        shutil.move(out_apk, apk_path)
        print(f"{apk_path}: patched {total_replacements} site(s)")
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    baksmali = sys.argv[1]
    smali = sys.argv[2]
    for apk in sys.argv[3:]:
        patch_apk(apk, baksmali, smali)
