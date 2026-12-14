#!/usr/bin/env python3
"""Build the Amicitia P5R Switch field hook into an APK asset.

The original trainer runs inside P5R's FlowScript VM. This script compiles the
Switch-targeted source using AtlusScriptCompiler and the Royal field.bf from
Amicitia's fldPack.pac. No game files supplied by the player are modified.
"""
from __future__ import annotations

import argparse
import re
import shutil
import subprocess
import tempfile
from pathlib import Path, PurePosixPath

from amicitia_pak import read_pak, self_test as pak_self_test

AMICITIA_REPO = "https://github.com/ShrineFox/Persona-5-Mod-Menu.git"
AMICITIA_COMMIT = "10cb31e5135a1685a753999fbde71a1b61fe66cc"
COMPILER_REPO = "https://github.com/tge-was-taken/Atlus-Script-Tools.git"
COMPILER_COMMIT = "05483fe12f9c482ee17f38ded2e115f4c55015b3"


def run(args: list[str], cwd: Path | None = None) -> None:
    print("+", " ".join(str(x) for x in args), flush=True)
    subprocess.run(args, cwd=cwd, check=True)


def checkout(repo: str, commit: str, destination: Path) -> None:
    destination.mkdir(parents=True, exist_ok=True)
    run(["git", "init", str(destination)])
    run(["git", "-C", str(destination), "remote", "add", "origin", repo])
    run(["git", "-C", str(destination), "fetch", "--depth", "1", "origin", commit])
    run(["git", "-C", str(destination), "checkout", "--detach", "FETCH_HEAD"])


def extract_royal_field_script(amicitia_root: Path) -> Path:
    pac = amicitia_root / "Assets" / "Royal" / "field" / "fldPack.pac"
    if not pac.is_file():
        raise FileNotFoundError(f"Missing Amicitia Royal Switch archive: {pac}")
    _, _, _, entries = read_pak(pac.read_bytes())
    matches = [(name, payload) for name, payload in entries
               if PurePosixPath(name.replace("\\", "/")).name.lower() == "field.bf"]
    if not matches:
        raise RuntimeError("fldPack.pac does not contain the required field.bf base script")
    target = amicitia_root / "Assets" / "Royal" / "field" / "etc" / "field.bf"
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(matches[-1][1])
    if target.stat().st_size < 256:
        raise RuntimeError("Extracted field.bf is unexpectedly small")
    return target


def decode_text(path: Path) -> str:
    raw = path.read_bytes()
    if raw.startswith((b"\xff\xfe", b"\xfe\xff")):
        return raw.decode("utf-16")
    return raw.decode("utf-8-sig")


def preprocess_flow(path: Path) -> None:
    text = decode_text(path)
    # Keep Royal and Switch code blocks; remove Vanilla, PS3, PS4 and PC blocks,
    # matching Amicitia's P5R_Switch builder configuration.
    text = text.replace("/* Vanilla Start */", "/* Vanilla Start ")
    text = text.replace("/* Vanilla End */", " Vanilla End */")
    for console in ("PS3", "PS4", "PC"):
        text = text.replace(f"/* {console} Start */", f"/* {console} Start ")
        text = text.replace(f"/* {console} End */", f" {console} End */")
    text = re.sub(r"/\*.*?\*/", "", text, flags=re.S)
    path.write_text(text, encoding="utf-16")


def preprocess_msg(path: Path) -> None:
    lines = decode_text(path).splitlines()
    output = []
    for line in lines:
        if "// Vanilla" in line or "//Vanilla" in line:
            continue
        line = line.replace("// Royal", "").replace("//Royal", "")
        line = line.replace("// Version", "[n]").replace("//Version", "[n]")
        if line:
            output.append(line)
    path.write_text("\n".join(output), encoding="utf-16")


def patch_compiler_terminal_label(compiler_source: Path) -> None:
    # A valid FlowScript label can point just past the final instruction in a
    # procedure. The upstream serializer only records instruction indices
    # while iterating actual instructions, so it misses this terminal boundary
    # and fails when it serializes the label. Map that boundary to the next
    # binary instruction index before writing the procedure's labels.
    source_path = compiler_source / "Source" / "AtlusScriptLibrary" / "FlowScriptLanguage" / "FlowScript.cs"
    source = source_path.read_text(encoding="utf-8-sig")
    anchor = "            // Convert labels in procedure after the instructions to remap the instruction indices\n"
    insertion = (
        "            // A label may point immediately after the final instruction.\n"
        "            foreach (var label in procedure.Labels)\n"
        "            {\n"
        "                if (!procedureInstructionListIndexToBinaryIndexMap.ContainsKey(label.InstructionIndex))\n"
        "                    procedureInstructionListIndexToBinaryIndexMap[label.InstructionIndex] = instructionBinaryIndex;\n"
        "            }\n\n"
        + anchor
    )
    if source.count(anchor) != 1:
        raise RuntimeError("AtlusScriptCompiler terminal-label patch did not match the pinned source")
    source_path.write_text(source.replace(anchor, insertion), encoding="utf-8")



def build(output: Path) -> None:
    pak_self_test()
    for tool in ("git", "dotnet"):
        if shutil.which(tool) is None:
            raise RuntimeError(f"{tool} is required to build the Amicitia Switch hook")
    output = output.resolve()
    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True)

    with tempfile.TemporaryDirectory(prefix="p5r-amicitia-") as temp_name:
        temp = Path(temp_name)
        amicitia = temp / "amicitia"
        compiler_source = temp / "atlus-script-tools"
        compiler_out = temp / "compiler"
        checkout(AMICITIA_REPO, AMICITIA_COMMIT, amicitia)
        checkout(COMPILER_REPO, COMPILER_COMMIT, compiler_source)

        base_script = extract_royal_field_script(amicitia)
        print(f"Extracted Royal Switch base script: {base_script} ({base_script.stat().st_size} bytes)")

        scripts_temp = temp / "Scripts"
        shutil.copytree(amicitia / "Scripts", scripts_temp)
        # field.flow imports ../../../../Assets/... relative to Scripts/Hook/FIELD/ETC.
        # Recreate the original builder's directory layout without copying the Assets tree.
        (temp / "Assets").symlink_to(amicitia / "Assets", target_is_directory=True)
        for flow in scripts_temp.rglob("*.flow"):
            preprocess_flow(flow)
        for msg in scripts_temp.rglob("*.msg"):
            preprocess_msg(msg)

        compiler_project = compiler_source / "Source" / "AtlusScriptCompiler" / "AtlusScriptCompiler.csproj"
        run([
            "dotnet", "publish", str(compiler_project), "-c", "Release",
            "-p:PublishAot=false", "-p:UseAppHost=false", "-o", str(compiler_out)
        ], cwd=compiler_source)
        compiler_dll = compiler_out / "AtlusScriptCompiler.dll"
        if not compiler_dll.is_file():
            raise RuntimeError("AtlusScriptCompiler publish did not produce AtlusScriptCompiler.dll")

        hook_source = scripts_temp / "Hook" / "FIELD" / "ETC" / "field.flow"
        if not hook_source.is_file():
            raise FileNotFoundError(f"Missing Amicitia field hook: {hook_source}")
        compiled = temp / "compiled" / "FIELD" / "ETC" / "FIELD.BF"
        compiled.parent.mkdir(parents=True, exist_ok=True)
        run([
            "dotnet", str(compiler_dll), str(hook_source), "-Compile",
            "-OutFormat", "V3BE", "-Encoding", "P5R_EFIGS",
            "-Library", "P5R", "-Out", str(compiled), "-Hook"
        ], cwd=compiler_out)
        if not compiled.is_file() or compiled.stat().st_size < 256:
            raise RuntimeError("AtlusScriptCompiler did not produce a valid Switch field hook")
        # Read the emitted BF back through the same compiler before packaging it.
        run([
            "dotnet", str(compiler_dll), str(compiled), "-Decompile",
            "-Encoding", "P5R_EFIGS", "-Library", "P5R"
        ], cwd=compiler_out)

        destination = output / "romfs" / "FIELD" / "ETC" / "FIELD.BF"
        destination.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(compiled, destination)
        (output / "BUILD_INFO.txt").write_text(
            f"Amicitia source: {AMICITIA_COMMIT}\n"
            f"Atlus Script Tools: {COMPILER_COMMIT}\n"
            "Target: Persona 5 Royal Nintendo Switch, FlowScript V3BE, P5R_EFIGS\n",
            encoding="utf-8"
        )
        print(f"Amicitia Switch hook ready: {destination} ({destination.stat().st_size} bytes)")


def self_test() -> None:
    pak_self_test()


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--output", type=Path)
    parser.add_argument("--self-test", action="store_true")
    args = parser.parse_args()
    if args.self_test:
        self_test()
    elif args.output:
        build(args.output)
    else:
        parser.error("--output is required unless --self-test is used")
