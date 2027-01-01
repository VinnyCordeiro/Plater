#!/usr/bin/env python3
"""Makes plater-gui.app self-contained, adds the third-party notices.

Usage: bundle.py APP QT_PREFIX PKGS_DIR
Run from the repository root, with llvm-otool and llvm-install-name-tool
on the PATH. QT_PREFIX is the conda-forge osx-arm64 environment.
"""
import glob
import json
import os
import plistlib
import re
import shutil
import struct
import subprocess
import sys

app, qt, pkgs = sys.argv[1:4]
contents = os.path.join(app, "Contents")
executable = os.path.join(contents, "MacOS", "plater-gui")
frameworks = os.path.join(contents, "Frameworks")
resources = os.path.join(contents, "Resources")
os.makedirs(frameworks, exist_ok=True)
os.makedirs(resources, exist_ok=True)


def run(*args):
    return subprocess.run(args, check=True, capture_output=True, text=True).stdout


def dependencies(path):
    return [line.split()[0] for line in run("llvm-otool", "-L", path).splitlines()[1:]]


# Fill in the application details that CMake leaves empty
with open("CMakeLists.txt") as f:
    version = re.search(r"VERSION\s+([0-9.]+)", f.read().split("project", 1)[1]).group(1)
plist_file = os.path.join(contents, "Info.plist")
with open(plist_file, "rb") as f:
    plist = plistlib.load(f)
plist.update({
    "CFBundleName": "Plater",
    "CFBundleIdentifier": "io.github.vinnycordeiro.plater",
    "CFBundleShortVersionString": version,
    "CFBundleVersion": version,
    "LSMinimumSystemVersion": "11.0",
    "NSHighResolutionCapable": True,
    "CFBundleIconFile": "plater.icns",
})
with open(plist_file, "wb") as f:
    plistlib.dump(plist, f)

# The macOS icon file: an ICNS container holding the 128 x 128 logo ("ic07")
with open("gui/img/plater.png", "rb") as f:
    png = f.read()
with open(os.path.join(resources, "plater.icns"), "wb") as f:
    f.write(b"icns" + struct.pack(">I", 16 + len(png)))
    f.write(b"ic07" + struct.pack(">I", 8 + len(png)) + png)

# Use the same libc++ as Qt, and look for libraries inside the bundle
run("llvm-install-name-tool", "-change", "/usr/lib/libc++.1.dylib",
    "@rpath/libc++.1.dylib", executable)
run("llvm-install-name-tool", "-add_rpath", "@executable_path/../Frameworks", executable)

queue = [executable]
copied = []  # paths relative to the Qt prefix
for plugin in ("platforms/libqcocoa.dylib", "styles/libqmacstyle.dylib",
               "imageformats/libqico.dylib"):
    target = os.path.join(contents, "PlugIns", plugin)
    os.makedirs(os.path.dirname(target), exist_ok=True)
    shutil.copy(os.path.join(qt, "plugins", plugin), target)
    copied.append("plugins/" + plugin)
    queue.append(target)

while queue:
    for dep in dependencies(queue.pop()):
        if dep.startswith(("/usr/lib/", "/System/")):
            continue
        name = os.path.basename(dep)
        source = os.path.join(qt, "lib", name)
        if name.endswith(".dylib") and "plugins/" in dep:
            continue  # a plugin's own install name
        if not os.path.exists(source):
            sys.exit("Missing library: " + dep)
        target = os.path.join(frameworks, name)
        if not os.path.exists(target):
            shutil.copy(source, target)  # follows the symlink
            copied.append("lib/" + name)
            queue.append(target)

with open(os.path.join(resources, "qt.conf"), "w") as f:
    f.write("[Paths]\nPlugins = PlugIns\n")

# --- Third-party notices, from the conda metadata ---
owners = {}
for meta_file in glob.glob(os.path.join(qt, "conda-meta", "*.json")):
    with open(meta_file) as f:
        meta = json.load(f)
    for path in meta["files"]:
        owners[path] = meta

found = {}
unknown = []
for path in copied:
    if path in owners:
        found[owners[path]["name"]] = owners[path]
    else:
        unknown.append(path)

licenses = os.path.join(resources, "licenses")
os.makedirs(licenses, exist_ok=True)
for text in glob.glob("packaging/licenses/*.txt"):
    shutil.copy(text, licenses)
shutil.copy("LICENSE", resources)

notices = """THIRD-PARTY NOTICES

Plater is distributed under CC BY-NC 3.0 (see LICENSE).

This package also includes the libraries listed below, as built by conda-forge.
Packaging only adjusts their search paths and signature. Qt is used under the
LGPLv3. The license texts are in the licenses folder.
"""
for name, meta in sorted(found.items()):
    package = os.path.join(pkgs, "%s-%s-%s" % (name, meta["version"], meta["build"]))
    about = {}
    about_file = os.path.join(package, "info", "about.json")
    if os.path.exists(about_file):
        with open(about_file) as f:
            about = json.load(f)
    notices += "\n%s %s\n" % (name, meta["version"])
    notices += "  License: %s\n" % meta.get("license", "see licenses folder")
    notices += "  Project: %s\n" % (about.get("home") or "")
    notices += "  Package: %s\n" % meta.get("url", "")
    notices += "  Build recipe: %s\n" % (about.get("extra", {}).get("remote_url")
                                         or "https://github.com/conda-forge")
    texts = os.path.join(package, "info", "licenses")
    if os.path.isdir(texts):
        shutil.copytree(texts, os.path.join(licenses, name), dirs_exist_ok=True)
    else:
        print("::warning::No license file shipped by " + name)

if unknown:
    notices += "\nFiles of unidentified origin:\n%s\n" % "\n".join(unknown)
    print("::warning::Files with no known package: " + " ".join(unknown))

with open(os.path.join(resources, "THIRD_PARTY_NOTICES.txt"), "w") as f:
    f.write(notices)

# The program looks next to its executable
for name in ("THIRD_PARTY_NOTICES.txt", "licenses", "LICENSE"):
    link = os.path.join(contents, "MacOS", name)
    if not os.path.lexists(link):
        os.symlink(os.path.join("..", "Resources", name), link)

print("Bundled %d libraries and plugins from %d packages" % (len(copied), len(found)))
