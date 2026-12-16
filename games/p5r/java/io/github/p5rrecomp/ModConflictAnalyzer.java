package io.github.p5rrecomp;

import java.io.File;
import java.io.IOException;
import java.io.RandomAccessFile;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

/**
 * Read-only CPK TOC analyzer used by the launcher to report file overrides.
 * It reads archive names and offsets only; it never extracts or modifies archives.
 */
final class ModConflictAnalyzer {
    private ModConflictAnalyzer() {}

    private static final class Owners {
        final ArrayList<Integer> mods = new ArrayList<>();
        String displayPath;
    }

    private static final class Group {
        int count;
        final int winner;
        final List<Integer> losers;
        final String folder;
        Group(int winner, List<Integer> losers, String folder) {
            this.winner = winner;
            this.losers = losers;
            this.folder = folder;
        }
    }

    static String[] analyze(String[] orderedSources) {
        if (orderedSources == null) return null;
        try {
            LinkedHashMap<String, Owners> ownersByPath = new LinkedHashMap<>();
            for (int mod = 0; mod < orderedSources.length; mod++) {
                File archive = new File(orderedSources[mod]);
                if (!archive.isFile()) throw new IOException("Missing CPK: " + archive);
                for (String path : readPaths(archive)) {
                    String key = pathKey(path);
                    Owners owners = ownersByPath.get(key);
                    if (owners == null) {
                        owners = new Owners();
                        ownersByPath.put(key, owners);
                        owners.displayPath = path;
                    }
                    if (owners.mods.isEmpty() || owners.mods.get(owners.mods.size() - 1) != mod)
                        owners.mods.add(mod);
                }
            }

            LinkedHashMap<String, Group> groups = new LinkedHashMap<>();
            for (Map.Entry<String, Owners> entry : ownersByPath.entrySet()) {
                List<Integer> mods = entry.getValue().mods;
                if (mods.size() < 2) continue;
                int winner = mods.get(mods.size() - 1);
                ArrayList<Integer> losers = new ArrayList<>(mods.subList(0, mods.size() - 1));
                String path = entry.getValue().displayPath;
                int slash = path.lastIndexOf('/');
                String folder = slash < 0 ? "." : path.substring(0, slash);
                String groupKey = folder + "\u0001" + winner + "\u0001" + losers.toString();
                Group group = groups.get(groupKey);
                if (group == null) {
                    group = new Group(winner, losers, folder);
                    groups.put(groupKey, group);
                }
                group.count++;
            }

            ArrayList<String> result = new ArrayList<>();
            for (Group group : groups.values()) {
                StringBuilder row = new StringBuilder();
                row.append(group.count).append('\t').append(group.winner).append('\t');
                for (int i = 0; i < group.losers.size(); i++) {
                    if (i > 0) row.append(',');
                    row.append(group.losers.get(i));
                }
                row.append('\t').append(group.folder);
                result.add(row.toString());
            }
            return result.toArray(new String[0]);
        } catch (Exception e) {
            android.util.Log.e("P5RLauncher", "Could not analyze mod CPK conflicts", e);
            return null;
        }
    }

    private static List<String> readPaths(File file) throws IOException {
        ArrayList<String> paths = new ArrayList<>();
        try (RandomAccessFile raf = new RandomAccessFile(file, "r")) {
            List<Map<String, Object>> headerRows = readUtf(readBlock(raf, 0, "CPK "));
            if (headerRows.isEmpty()) throw new IOException("CPK header has no rows");
            Map<String, Object> header = headerRows.get(0);
            long tocOffset = number(header.get("TocOffset"));
            long contentOffset = number(header.get("ContentOffset"));
            if (tocOffset <= 0) {
                throw new IOException("CPK has no named TOC (ITOC-only archives are unsupported)");
            }
            List<Map<String, Object>> rows = readUtf(readBlock(raf, tocOffset, "TOC "));
            for (Map<String, Object> row : rows) {
                String dir = string(row.get("DirName"));
                String name = string(row.get("FileName"));
                if (name.isEmpty()) continue;
                String path = dir.isEmpty() ? name : dir + "/" + name;
                path = path.replace('\\', '/');
                while (path.startsWith("/")) path = path.substring(1);
                paths.add(path);
            }
        }
        return paths;
    }

    private static byte[] readBlock(RandomAccessFile raf, long offset, String magic) throws IOException {
        if (offset < 0 || offset > raf.length() - 16) throw new IOException("Invalid " + magic + " offset");
        raf.seek(offset);
        byte[] header = new byte[16];
        raf.readFully(header);
        String found = new String(header, 0, 4, StandardCharsets.US_ASCII);
        if (!magic.equals(found)) throw new IOException("Expected " + magic + ", found " + found);
        long size = ByteBuffer.wrap(header, 8, 8).order(ByteOrder.LITTLE_ENDIAN).getLong();
        if (size < 0 || size > 128L * 1024L * 1024L || size > raf.length() - offset - 16)
            throw new IOException("Invalid " + magic + " block size: " + size);
        byte[] data = new byte[(int) size];
        raf.readFully(data);
        return data;
    }

    private static List<Map<String, Object>> readUtf(byte[] input) throws IOException {
        byte[] data = unmask(input);
        if (data.length < 0x20) throw new IOException("Truncated @UTF table");
        ByteBuffer b = ByteBuffer.wrap(data).order(ByteOrder.BIG_ENDIAN);
        long rowsOff = b.getShort(10) & 0xffffL;
        long stringsOff = b.getInt(12) & 0xffffffffL;
        long dataOff = b.getInt(16) & 0xffffffffL;
        int columns = b.getShort(24) & 0xffff;
        int rowLength = b.getShort(26) & 0xffff;
        long rowCount = b.getInt(28) & 0xffffffffL;
        long rowsBase = 8L + rowsOff;
        long stringsBase = 8L + stringsOff;
        long dataBase = 8L + dataOff;
        if (columns > 512 || rowCount > 2_000_000L || rowsBase > data.length
                || stringsBase > data.length || dataBase > data.length)
            throw new IOException("Invalid @UTF table dimensions");

        ArrayList<Column> defs = new ArrayList<>();
        int p = 0x20;
        for (int i = 0; i < columns; i++) {
            if (p > data.length - 5) throw new IOException("Truncated @UTF column definitions");
            int flags = data[p] & 0xff;
            long nameOffset = b.getInt(p + 1) & 0xffffffffL;
            p += 5;
            int storage = flags & 0xf0;
            int type = flags & 0x0f;
            Object constant = null;
            if (storage == 0x30) {
                Value value = readValue(b, data, p, type, stringsBase, dataBase);
                constant = value.value;
                p += value.bytes;
            }
            defs.add(new Column(readCString(data, stringsBase + nameOffset), storage, type, constant));
        }

        if (rowLength < 0 || rowsBase + rowCount * rowLength > data.length)
            throw new IOException("Invalid @UTF row bounds");
        ArrayList<Map<String, Object>> rows = new ArrayList<>((int) rowCount);
        for (int r = 0; r < (int) rowCount; r++) {
            int pos = (int) (rowsBase + (long) r * rowLength);
            LinkedHashMap<String, Object> row = new LinkedHashMap<>();
            for (Column col : defs) {
                if (col.storage == 0x50) {
                    Value value = readValue(b, data, pos, col.type, stringsBase, dataBase);
                    row.put(col.name, value.value);
                    pos += value.bytes;
                } else if (col.storage == 0x30) {
                    row.put(col.name, col.constant);
                } else {
                    row.put(col.name, null);
                }
            }
            rows.add(row);
        }
        return rows;
    }

    private static final class Column {
        final String name;
        final int storage, type;
        final Object constant;
        Column(String name, int storage, int type, Object constant) {
            this.name = name; this.storage = storage; this.type = type; this.constant = constant;
        }
    }

    private static final class Value {
        final Object value;
        final int bytes;
        Value(Object value, int bytes) { this.value = value; this.bytes = bytes; }
    }

    private static Value readValue(ByteBuffer b, byte[] data, int p, int type,
                                   long stringsBase, long dataBase) throws IOException {
        if (p < 0 || p > data.length) throw new IOException("Invalid @UTF value offset");
        switch (type) {
            case 0: return new Value((long) (data[p] & 0xff), 1);
            case 1: return new Value((long) data[p], 1);
            case 2: return new Value((long) (b.getShort(p) & 0xffff), 2);
            case 3: return new Value((long) b.getShort(p), 2);
            case 4: return new Value(b.getInt(p) & 0xffffffffL, 4);
            case 5: return new Value((long) b.getInt(p), 4);
            case 6: return new Value(b.getLong(p), 8);
            case 7: return new Value(b.getLong(p), 8);
            case 8: return new Value((double) b.getFloat(p), 4);
            case 9: return new Value(b.getDouble(p), 8);
            case 10: {
                long off = b.getInt(p) & 0xffffffffL;
                return new Value(readCString(data, stringsBase + off), 4);
            }
            case 11: {
                long off = b.getInt(p) & 0xffffffffL;
                long len = b.getInt(p + 4) & 0xffffffffL;
                if (dataBase + off + len > data.length) throw new IOException("Invalid @UTF data field");
                return new Value(null, 8);
            }
            default: throw new IOException("Unsupported @UTF type " + type);
        }
    }

    private static byte[] unmask(byte[] input) throws IOException {
        if (input.length >= 4 && input[0] == '@' && input[1] == 'U'
                && input[2] == 'T' && input[3] == 'F') return input;
        byte[] out = new byte[input.length];
        long mask = 0x655f;
        for (int i = 0; i < input.length; i++) {
            out[i] = (byte) (input[i] ^ (mask & 0xff));
            mask = (mask * 0x4115L) & 0xffffffffL;
        }
        if (out.length < 4 || out[0] != '@' || out[1] != 'U' || out[2] != 'T' || out[3] != 'F')
            throw new IOException("Invalid @UTF table signature");
        return out;
    }

    private static String readCString(byte[] data, long offset) throws IOException {
        if (offset < 0 || offset >= data.length) throw new IOException("Invalid @UTF string offset");
        int p = (int) offset;
        int end = p;
        while (end < data.length && data[end] != 0) end++;
        if (end == data.length) throw new IOException("Unterminated @UTF string");
        return new String(data, p, end - p, StandardCharsets.UTF_8);
    }

    private static long number(Object value) {
        return value instanceof Number ? ((Number) value).longValue() : 0L;
    }

    private static String string(Object value) {
        return value instanceof String ? (String) value : "";
    }

    private static String pathKey(String path) {
        String normalized = path.replace('\\', '/');
        while (normalized.startsWith("/")) normalized = normalized.substring(1);
        while (normalized.contains("//")) normalized = normalized.replace("//", "/");
        return normalized.toLowerCase(java.util.Locale.ROOT);
    }
}
