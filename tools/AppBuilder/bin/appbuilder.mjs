#!/usr/bin/env node
/**
 * ESP32-AppBuilder v0.1.0
 *
 * Packages precompiled ESP32 / ESP32-S3 binaries (from PlatformIO, Arduino IDE,
 * ESP-IDF, or any build system) into static distribution files:
 *   - install.bin   (full merged flash image for USB installation at 0x0)
 *   - firmware.bin  (application-only binary for HTTPS OTA)
 *   - manifest.json (ESP Web Tools manifest)
 *   - update.json   (ESP32-AppUpdate OTA manifest with SHA-256 & hardware metadata)
 *
 * Zero external npm dependencies; requires Node.js >= 18.
 */

import crypto from "node:crypto";
import fs from "node:fs";
import path from "node:path";

const PARTITION_ENTRY_SIZE = 32;
const PARTITION_MAGIC = 0x50aa; // little-endian 0xAA 0x50
const ESP_IMAGE_MAGIC = 0xe9;

function printHelp() {
  console.log(`ESP32-AppBuilder v0.1.0

Usage:
  node bin/appbuilder.mjs --config <builder.json> [overrides...]
  node bin/appbuilder.mjs --app-id <id> --app-name <name> --version <semver> \\
      --board <board> --firmware <firmware.bin> --out <dir> [options]

Options:
  --config <path>          JSON config file with default arguments
  --app-id <id>            Application identifier (e.g. ch.calmtechnology.appdemo)
  --app-name <name>        Human-readable app name (e.g. AppDemo)
  --version <x.y.z>        Semantic version (e.g. 0.1.0)
  --chip <family>          Chip family (default: ESP32-S3)
  --board <id>             Target board ID (e.g. m5stack-cores3)
  --compatible <csv>       Comma-separated additional compatible board IDs
  --min-flash-mb <n>       Minimum flash size in MB (default: 16)
  --bootloader <path>      Path to bootloader.bin (required unless --ota-only)
  --partitions <path>      Path to partitions.bin (recommended for validation)
  --boot-app0 <path>       Optional path to boot_app0.bin
  --firmware <path>        Path to compiled firmware.bin (required)
  --bootloader-addr <hex>  Bootloader offset (default: 0x0 for ESP32-S3, 0x1000 for ESP32)
  --partitions-addr <hex>  Partition table offset (default: 0x8000)
  --boot-app0-addr <hex>   boot_app0 offset (default: 0xe000)
  --app-addr <hex>         Application offset (default: 0x10000)
  --base-url <url>         Public HTTPS base URL where output files will be hosted
  --notes-fr <text>        French release notes
  --notes-en <text>        English release notes
  --out <dir>              Output directory (required)
  --ota-only               Only generate firmware.bin and update.json (keep existing USB install.bin/manifest.json)
  --help                   Show this help
`);
}

function parseArgs(argv) {
  const args = {};
  for (let i = 0; i < argv.length; i++) {
    const token = argv[i];
    if (!token.startsWith("--")) continue;
    const key = token.slice(2);
    if (key === "help" || key === "ota-only") {
      args[key] = true;
    } else if (i + 1 < argv.length) {
      args[key] = argv[++i];
    } else {
      throw new Error(`Missing value for --${key}`);
    }
  }
  return args;
}

function parseHexOrInt(value, fallback) {
  if (value === undefined || value === null || value === "") return fallback;
  if (typeof value === "number") return value;
  const parsed = Number.parseInt(String(value), String(value).startsWith("0x") ? 16 : 10);
  if (Number.isNaN(parsed) || parsed < 0) {
    throw new Error(`Invalid numeric offset: ${value}`);
  }
  return parsed;
}

function sha256Buffer(buf) {
  return crypto.createHash("sha256").update(buf).digest("hex");
}

function assertSemVer(version) {
  if (!/^\d+\.\d+\.\d+$/.test(version)) {
    throw new Error(`Invalid semantic version '${version}' (expected MAJOR.MINOR.PATCH)`);
  }
}

function parsePartitionTable(partBuf) {
  const entries = [];
  for (let offset = 0; offset + PARTITION_ENTRY_SIZE <= partBuf.length; offset += PARTITION_ENTRY_SIZE) {
    const magic = partBuf.readUInt16LE(offset);
    if (magic === 0xffff) break;
    if (magic === 0xebeb) continue; // MD5 checksum entry
    if (magic !== PARTITION_MAGIC) {
      throw new Error(`Unexpected partition magic 0x${magic.toString(16)} at offset ${offset}`);
    }
    const type = partBuf.readUInt8(offset + 2);
    const subtype = partBuf.readUInt8(offset + 3);
    const pOffset = partBuf.readUInt32LE(offset + 4);
    const pSize = partBuf.readUInt32LE(offset + 8);
    const nameBytes = partBuf.subarray(offset + 12, offset + 28);
    const nulIdx = nameBytes.indexOf(0);
    const name = nameBytes.subarray(0, nulIdx === -1 ? nameBytes.length : nulIdx).toString("utf8");
    const flags = partBuf.readUInt32LE(offset + 28);
    entries.push({ name, type, subtype, offset: pOffset, size: pSize, flags });
  }
  return entries;
}

function validatePartitionTable(entries, expectedAppAddr, firmwareSize) {
  if (entries.length === 0) {
    throw new Error("Partition table contains zero valid entries");
  }

  const nvs = entries.find((e) => e.type === 0x01 && e.subtype === 0x02);
  const otadata = entries.find((e) => e.type === 0x01 && e.subtype === 0x00);
  const ota0 = entries.find((e) => e.type === 0x00 && e.subtype === 0x10);
  const ota1 = entries.find((e) => e.type === 0x00 && e.subtype === 0x11);

  if (!nvs) {
    throw new Error("Partition table missing 'nvs' partition (required to preserve Wi-Fi settings across OTA)");
  }
  if (!otadata) {
    throw new Error("Partition table missing 'otadata' partition (required for OTA slot switching)");
  }
  if (!ota0 || !ota1) {
    throw new Error("Partition table must define both 'ota_0' and 'ota_1' partitions");
  }

  if (ota0.offset !== expectedAppAddr) {
    throw new Error(
      `App flash offset mismatch: expected 0x${expectedAppAddr.toString(16)}, ` +
        `but ota_0 in partitions.bin starts at 0x${ota0.offset.toString(16)}`
    );
  }

  const maxOtaSize = Math.min(ota0.size, ota1.size);
  if (firmwareSize > maxOtaSize) {
    throw new Error(
      `Firmware size (${firmwareSize} B) exceeds OTA partition limit (${maxOtaSize} B)`
    );
  }

  return { nvs, otadata, ota0, ota1, maxOtaSize };
}

function mergeFlashSegments(segments) {
  const sorted = [...segments].sort((a, b) => a.offset - b.offset);

  for (let i = 0; i < sorted.length; i++) {
    const cur = sorted[i];
    if (cur.offset < 0) {
      throw new Error(`Negative offset for segment ${cur.name}`);
    }
    if (i > 0) {
      const prev = sorted[i - 1];
      const prevEnd = prev.offset + prev.data.length;
      if (prevEnd > cur.offset) {
        throw new Error(
          `Flash segment overlap: ${prev.name} ends at 0x${prevEnd.toString(16)}, ` +
            `overlapping ${cur.name} at 0x${cur.offset.toString(16)}`
        );
      }
    }
  }

  const last = sorted[sorted.length - 1];
  const totalSize = last.offset + last.data.length;
  const merged = Buffer.alloc(totalSize, 0xff);

  for (const seg of sorted) {
    seg.data.copy(merged, seg.offset);
  }
  return merged;
}

function main() {
  const cli = parseArgs(process.argv.slice(2));
  if (cli.help || Object.keys(cli).length === 0) {
    printHelp();
    process.exit(0);
  }

  let cfg = {};
  let cfgDir = process.cwd();
  if (cli.config) {
    const cfgPath = path.resolve(cli.config);
    cfgDir = path.dirname(cfgPath);
    cfg = JSON.parse(fs.readFileSync(cfgPath, "utf8"));
  }

  const resolveInput = (val) => (val ? path.resolve(cfgDir, val) : undefined);

  const appId = cli["app-id"] ?? cfg.app_id;
  const appName = cli["app-name"] ?? cfg.app_name;
  const version = cli.version ?? cfg.version;
  const chip = cli.chip ?? cfg.chip ?? "ESP32-S3";
  const board = cli.board ?? cfg.board;
  const minFlashMb = parseHexOrInt(cli["min-flash-mb"] ?? cfg.min_flash_mb, 16);
  const otaOnly = Boolean(cli["ota-only"] ?? cfg.ota_only ?? false);
  const baseUrl = (cli["base-url"] ?? cfg.base_url ?? "").replace(/\/+$/, "");
  const notesFr = cli["notes-fr"] ?? cfg.release_notes?.fr ?? "";
  const notesEn = cli["notes-en"] ?? cfg.release_notes?.en ?? "";
  const compatibleBoards = cli.compatible
    ? cli.compatible.split(",").map((s) => s.trim()).filter(Boolean)
    : cfg.compatible_boards ?? [board];

  const defaultBootAddr = chip.toUpperCase() === "ESP32" ? 0x1000 : 0x0;
  const bootloaderAddr = parseHexOrInt(cli["bootloader-addr"] ?? cfg.addresses?.bootloader, defaultBootAddr);
  const partitionsAddr = parseHexOrInt(cli["partitions-addr"] ?? cfg.addresses?.partitions, 0x8000);
  const bootApp0Addr = parseHexOrInt(cli["boot-app0-addr"] ?? cfg.addresses?.boot_app0, 0xe000);
  const appAddr = parseHexOrInt(cli["app-addr"] ?? cfg.addresses?.app, 0x10000);

  const firmwarePath = cli.firmware ? path.resolve(cli.firmware) : resolveInput(cfg.inputs?.firmware);
  const bootloaderPath = cli.bootloader ? path.resolve(cli.bootloader) : resolveInput(cfg.inputs?.bootloader);
  const partitionsPath = cli.partitions ? path.resolve(cli.partitions) : resolveInput(cfg.inputs?.partitions);
  const bootApp0Path = cli["boot-app0"] ? path.resolve(cli["boot-app0"]) : resolveInput(cfg.inputs?.boot_app0);
  const outDir = cli.out ? path.resolve(cli.out) : resolveInput(cfg.out_dir);

  if (!appId || !appName || !version || !board || !firmwarePath || !outDir) {
    throw new Error("Missing required arguments: --app-id, --app-name, --version, --board, --firmware, --out");
  }
  assertSemVer(version);

  if (!fs.existsSync(firmwarePath)) {
    throw new Error(`Firmware binary not found: ${firmwarePath}`);
  }
  const firmwareBuf = fs.readFileSync(firmwarePath);
  if (firmwareBuf.length === 0 || firmwareBuf[0] !== ESP_IMAGE_MAGIC) {
    throw new Error(
      `Invalid ESP32 firmware image '${firmwarePath}': expected magic byte 0xE9, got 0x${(
        firmwareBuf[0] ?? 0
      ).toString(16)}`
    );
  }

  let otaPartitionSize = 0x300000;
  let partitionsBuf = null;
  if (partitionsPath) {
    if (!fs.existsSync(partitionsPath)) {
      throw new Error(`Partition table binary not found: ${partitionsPath}`);
    }
    partitionsBuf = fs.readFileSync(partitionsPath);
    const entries = parsePartitionTable(partitionsBuf);
    const validated = validatePartitionTable(entries, appAddr, firmwareBuf.length);
    otaPartitionSize = validated.maxOtaSize;
    const pct = ((firmwareBuf.length / otaPartitionSize) * 100).toFixed(2);
    console.log(
      `[AppBuilder] Partition table verified: ota_0=0x${validated.ota0.offset.toString(16)} ` +
        `(${validated.ota0.size} B), ota_1=0x${validated.ota1.offset.toString(16)} ` +
        `(${validated.ota1.size} B) | Firmware uses ${pct}%`
    );
  }

  fs.mkdirSync(outDir, { recursive: true });

  // 1. Write OTA firmware.bin
  const outFirmwarePath = path.join(outDir, "firmware.bin");
  fs.writeFileSync(outFirmwarePath, firmwareBuf);
  const firmwareSha256 = sha256Buffer(firmwareBuf);
  console.log(`[AppBuilder] Wrote firmware.bin (${firmwareBuf.length} B, sha256=${firmwareSha256})`);

  // 2. Write USB install.bin + manifest.json (unless --ota-only)
  let usbInstallMeta = undefined;
  const outInstallPath = path.join(outDir, "install.bin");
  const outManifestPath = path.join(outDir, "manifest.json");

  if (!otaOnly) {
    if (!bootloaderPath || !fs.existsSync(bootloaderPath)) {
      throw new Error(`Bootloader binary required for USB image: ${bootloaderPath}`);
    }
    if (!partitionsBuf) {
      throw new Error("partitions.bin is required to build install.bin");
    }

    const bootloaderBuf = fs.readFileSync(bootloaderPath);
    if (bootloaderBuf.length === 0 || bootloaderBuf[0] !== ESP_IMAGE_MAGIC) {
      throw new Error(`Invalid bootloader binary '${bootloaderPath}' (missing 0xE9 magic byte)`);
    }

    const segments = [
      { name: "bootloader.bin", offset: bootloaderAddr, data: bootloaderBuf },
      { name: "partitions.bin", offset: partitionsAddr, data: partitionsBuf },
      { name: "firmware.bin", offset: appAddr, data: firmwareBuf },
    ];

    if (bootApp0Path && fs.existsSync(bootApp0Path)) {
      const bootApp0Buf = fs.readFileSync(bootApp0Path);
      segments.push({ name: "boot_app0.bin", offset: bootApp0Addr, data: bootApp0Buf });
    }

    const mergedBuf = mergeFlashSegments(segments);
    fs.writeFileSync(outInstallPath, mergedBuf);
    const installSha256 = sha256Buffer(mergedBuf);
    console.log(`[AppBuilder] Wrote install.bin (${mergedBuf.length} B, sha256=${installSha256})`);

    const manifestObj = {
      name: appName,
      version,
      new_install_prompt_erase: true,
      builds: [
        {
          chipFamily: chip,
          parts: [
            {
              path: "install.bin",
              offset: 0,
            },
          ],
        },
      ],
    };
    fs.writeFileSync(outManifestPath, `${JSON.stringify(manifestObj, null, 2)}\n`, "utf8");
    console.log(`[AppBuilder] Wrote manifest.json (ESP Web Tools)`);

    usbInstallMeta = {
      manifest_url: baseUrl ? `${baseUrl}/manifest.json` : "manifest.json",
      file: "install.bin",
      size: mergedBuf.length,
      sha256: installSha256,
    };
  } else if (fs.existsSync(outInstallPath)) {
    const existingInstall = fs.readFileSync(outInstallPath);
    usbInstallMeta = {
      manifest_url: baseUrl ? `${baseUrl}/manifest.json` : "manifest.json",
      file: "install.bin",
      size: existingInstall.length,
      sha256: sha256Buffer(existingInstall),
    };
    console.log(`[AppBuilder] --ota-only: preserved existing install.bin & manifest.json`);
  }

  // 3. Write OTA update.json
  const updateObj = {
    schema_version: 1,
    app_id: appId,
    app_name: appName,
    version,
    release_date: new Date().toISOString(),
    release_notes: {
      fr: notesFr,
      en: notesEn,
    },
    hardware: {
      chip,
      board,
      compatible_boards: compatibleBoards,
      min_flash_mb: minFlashMb,
      ota_partition_size: otaPartitionSize,
    },
    firmware: {
      url: baseUrl ? `${baseUrl}/firmware.bin` : "firmware.bin",
      size: firmwareBuf.length,
      sha256: firmwareSha256,
    },
    ...(usbInstallMeta ? { usb_install: usbInstallMeta } : {}),
  };

  const outUpdatePath = path.join(outDir, "update.json");
  fs.writeFileSync(outUpdatePath, `${JSON.stringify(updateObj, null, 2)}\n`, "utf8");
  console.log(`[AppBuilder] Wrote update.json (version=${version})`);
}

try {
  main();
} catch (err) {
  console.error(`[AppBuilder][ERROR] ${err.message}`);
  process.exit(1);
}
