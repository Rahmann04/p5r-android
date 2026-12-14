#!/usr/bin/env python3
"""Build Amicitia P5R Switch loose RomFS hooks and texture assets.

The Switch builder uses PlatformType.New: compiled .BF hooks are emitted as
loose files under FIELD/<PACK>/ETC, never repacked into source .PAC archives.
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


def extract_royal_field_script(amicitia_root: Path, archive_name: str, script_name: str) -> Path:
    pac = amicitia_root / "Assets" / "Royal" / "field" / archive_name
    if not pac.is_file():
        raise FileNotFoundError(f"Missing Amicitia Royal Switch archive: {pac}")
    _, _, _, entries = read_pak(pac.read_bytes())
    wanted = script_name.lower()
    matches = [(name, payload) for name, payload in entries
               if PurePosixPath(name.replace("\\", "/")).name.lower() == wanted]
    if not matches:
        raise RuntimeError(f"{archive_name} does not contain the required {script_name} base script")
    target = amicitia_root / "Assets" / "Royal" / "field" / "etc" / script_name.lower()
    target.parent.mkdir(parents=True, exist_ok=True)
    target.write_bytes(matches[-1][1])
    if target.stat().st_size < 256:
        raise RuntimeError(f"Extracted {script_name} is unexpectedly small")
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
        patch_compiler_terminal_label(compiler_source)

        hook_specs = (
            ("field.flow", "fldPack.pac", "field.bf", "FIELD.BF"),
            ("at_dng.flow", "atDngPack.pac", "at_dng.bf", "AT_DNG.BF"),
            ("dungeon.flow", "dngPack.pac", "dungeon.bf", "DUNGEON.BF"),
        )
        for _, archive_name, script_name, _ in hook_specs:
            base_script = extract_royal_field_script(amicitia, archive_name, script_name)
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

        destination_dir = output / "romfs" / "FIELD"
        destination_dir.mkdir(parents=True, exist_ok=True)
        for source_name, archive_name, script_name, output_name in hook_specs:
            hook_source = scripts_temp / "Hook" / "FIELD" / "ETC" / source_name
            if not hook_source.is_file():
                raise FileNotFoundError(f"Missing Amicitia Switch hook: {hook_source}")
            compiled = temp / "compiled" / "FIELD" / "ETC" / output_name
            compiled.parent.mkdir(parents=True, exist_ok=True)
            run([
                "dotnet", str(compiler_dll), str(hook_source), "-Compile",
                "-OutFormat", "V3BE", "-Encoding", "P5R_EFIGS",
                "-Library", "P5R", "-Out", str(compiled), "-Hook"
            ], cwd=compiler_out)
            if not compiled.is_file() or compiled.stat().st_size < 256:
                raise RuntimeError(f"AtlusScriptCompiler did not produce a valid Switch hook: {output_name}")
            run([
                "dotnet", str(compiler_dll), str(compiled), "-Decompile",
                "-Encoding", "P5R_EFIGS", "-Library", "P5R"
            ], cwd=compiler_out)

            # PlatformType.New (Switch) emits loose .BF files, not repacked .PAC archives.
            pack_dir = {
                "fldPack.pac": "FLDPACK",
                "atDngPack.pac": "ATDNGPACK",
                "dngPack.pac": "DNGPACK",
            }[archive_name]
            destination = destination_dir / pack_dir / "ETC" / output_name
            destination.parent.mkdir(parents=True, exist_ok=True)
            compiled_bytes = compiled.read_bytes()
            shutil.copy2(compiled, destination)
            if destination.read_bytes() != compiled_bytes:
                raise RuntimeError(f"Switch loose hook failed verification: {destination}")
            print(f"Amicitia Switch hook ready: {destination} ({destination.stat().st_size} bytes)")

        # The original Switch package also ships the menu's custom DDS texture files.
        texture_root = amicitia / "Assets" / "test"
        if not texture_root.is_dir():
            raise FileNotFoundError(f"Missing Amicitia texture assets: {texture_root}")
        # Match the upstream Switch builder, which uppercases every output path.
        texture_output = output / "romfs" / "TEST"
        texture_paths_seen: set[str] = set()
        for source in sorted(texture_root.rglob("*")):
            if not source.is_file():
                continue
            relative = Path(*(part.upper() for part in source.relative_to(texture_root).parts))
            target = texture_output / relative
            key = relative.as_posix()
            if key in texture_paths_seen:
                raise RuntimeError(f"Texture path collision after Switch uppercasing: {key}")
            texture_paths_seen.add(key)
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copy2(source, target)
        texture_paths = sorted(
            path.relative_to(output / "romfs").as_posix()
            for path in texture_output.rglob("*") if path.is_file()
        )
        if not texture_paths:
            raise RuntimeError("Amicitia texture asset directory is empty")
        (output / "romfs" / "AMICITIA_ASSETS.txt").write_text(
            "\n".join(texture_paths) + "\n", encoding="utf-8"
        )

        (output / "BUILD_INFO.txt").write_text(
            f"Amicitia source: {AMICITIA_COMMIT}\n"
            f"Atlus Script Tools: {COMPILER_COMMIT}\n"
            "Target: Persona 5 Royal Nintendo Switch, FlowScript V3BE, P5R_EFIGS\n"
            "Loose Switch hooks: FIELD/FLDPACK/ETC/FIELD.BF, FIELD/ATDNGPACK/ETC/AT_DNG.BF, FIELD/DNGPACK/ETC/DUNGEON.BF\n"
            f"Texture assets: {len(texture_paths)}\n",
            encoding="utf-8"
        )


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
