from fnmatch import fnmatch
import gzip
from pathlib import Path
import shutil
import subprocess
import sys

Import("env")


def ensure_packages():
  packages = {
      "minify_html": "minify-html",
      "rcssmin": "rcssmin",
      "rjsmin": "rjsmin",
  }
  missing = []
  for mod, pkg in packages.items():
    try:
      __import__(mod)
    except ImportError:
      missing.append(pkg)
  if missing:
    subprocess.check_call([sys.executable, "-m", "pip", "install", *missing])


def clear_directory(target_dir: Path):
  target_dir.mkdir(parents=True, exist_ok=True)
  for entry in target_dir.iterdir():
    if entry.is_dir() and not entry.is_symlink():
      shutil.rmtree(entry)
    else:
      entry.unlink()


def normalize_pattern(raw: str) -> str:
  p = raw.strip().replace("\\", "/").lstrip("/")
  if p.endswith("/"):
    p += "*"
  return p.lower()


def load_webignore(ignore_file: Path) -> tuple[list[str], list[str], list[str]]:
  skip_files: list[str] = []
  copy_as_is: list[str] = []
  gzip_only: list[str] = []

  if not ignore_file.exists():
    print(f"[web] Keine .webignore gefunden unter: {ignore_file}")
    return skip_files, copy_as_is, gzip_only

  for raw_line in ignore_file.read_text(encoding="utf-8-sig").splitlines():
    line = raw_line.strip()
    if not line or line.startswith("#"):
      continue

    if line.lower().startswith("skip:"):
      pattern = normalize_pattern(line[len("skip:") :])
      if pattern:
        skip_files.append(pattern)
    elif line.lower().startswith("gzip:"):
      pattern = normalize_pattern(line[len("gzip:") :])
      if pattern:
        gzip_only.append(pattern)
    else:
      pattern = normalize_pattern(line)
      if pattern:
        copy_as_is.append(pattern)

  print(
      f"[web] .webignore geladen -> skip={skip_files}, "
      f"copy={copy_as_is}, gzip={gzip_only}"
  )
  return skip_files, copy_as_is, gzip_only


def matches_any(rel_posix: str, filename: str, patterns: list[str]) -> bool:
  rel_l = rel_posix.replace("\\", "/").lower()
  name_l = filename.lower()
  for p in patterns:
    if fnmatch(rel_l, p) or fnmatch(name_l, p):
      return True
    if not p.endswith("/*") and rel_l.startswith(f"{p}/"):
      return True
  return False


def format_savings(before: int, after: int) -> str:
  if before == 0:
    return "0 B -> 0 B (0.0%)"
  saved_pct = (1.0 - (after / before)) * 100.0
  return f"{before} B -> {after} B (-{saved_pct:.1f}%)"


def build_web_assets(source=None, target=None, env=None):
  project_dir = Path(env.subst("$PROJECT_DIR"))
  src_dir = project_dir / "web_src"
  data_dir = project_dir / "data"

  clear_directory(data_dir)
  print(f"[web] Zielverzeichnis geleert: {data_dir}")

  ensure_packages()
  import minify_html
  import rcssmin
  import rjsmin

  if not src_dir.exists():
    print(f"[web] Uebersprungen: {src_dir} existiert nicht.")
    return

  skip_files, copy_as_is, gzip_only = load_webignore(src_dir / ".webignore")

  compress_exts = {".html", ".htm", ".css", ".js", ".svg", ".json"}
  total_before = 0
  total_after = 0

  for src_file in sorted(src_dir.rglob("*")):
    if not src_file.is_file() or src_file.name.lower() == ".webignore":
      continue

    rel_path = src_file.relative_to(src_dir)
    rel_posix = rel_path.as_posix()
    ext = src_file.suffix.lower()

    # 1. Komplett ueberspringen
    if matches_any(rel_posix, src_file.name, skip_files):
      print(f"[web] [skip]   {rel_posix}")
      continue

    orig_size = src_file.stat().st_size

    # 2. Komplett unveraendert kopieren
    if (
        matches_any(rel_posix, src_file.name, copy_as_is)
        or ext not in compress_exts
    ):
      dst_file = data_dir / rel_path
      dst_file.parent.mkdir(parents=True, exist_ok=True)
      shutil.copy2(src_file, dst_file)
      total_before += orig_size
      total_after += orig_size
      print(f"[web] [copy]   {rel_posix}: {orig_size} B (unveraendert)")
      continue

    raw_bytes = src_file.read_bytes()

    # 3. Nicht minifizieren, nur mit gzip packen
    if matches_any(rel_posix, src_file.name, gzip_only):
      payload = raw_bytes
      mode = "gzip"
    else:
      # 4. Normal minifizieren und mit gzip packen
      raw_text = raw_bytes.decode("utf-8")
      if ext in {".html", ".htm"}:
        processed = minify_html.minify(
            raw_text,
            minify_js=True,
            minify_css=True,
        )
      elif ext == ".css":
        processed = rcssmin.cssmin(raw_text)
      elif ext == ".js":
        processed = rjsmin.jsmin(raw_text)
      else:
        processed = raw_text
      payload = processed.encode("utf-8")
      mode = "min+gz"

    dst_file = data_dir / f"{rel_path}.gz"
    dst_file.parent.mkdir(parents=True, exist_ok=True)
    with gzip.open(dst_file, "wb", compresslevel=9) as f:
      f.write(payload)

    final_size = dst_file.stat().st_size
    total_before += orig_size
    total_after += final_size
    print(
        f"[web] [{mode:6s}] {rel_posix} -> {rel_posix}.gz: "
        f"{format_savings(orig_size, final_size)}"
    )

  print(
      f"[web] Gesamt in data/: {format_savings(total_before, total_after)} "
      f"(gespart: {total_before - total_after} B)"
  )


if any(t in COMMAND_LINE_TARGETS for t in ("buildfs", "uploadfs", "uploadfsota")):
  build_web_assets(env=env)
else:
  env.AddPreAction("$BUILD_DIR/littlefs.bin", build_web_assets)
  env.AddPreAction("$BUILD_DIR/spiffs.bin", build_web_assets)

