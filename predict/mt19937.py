import argparse
import re
from pathlib import Path


class MT19937_32:
    """Exact C++ std::mt19937 (32-bit Mersenne Twister) implementation."""
    N = 624
    M = 397
    MATRIX_A = 0x9908B0DF
    UPPER_MASK = 0x80000000
    LOWER_MASK = 0x7FFFFFFF
    MASK = 0xFFFFFFFF

    def __init__(self, seed: int):
        self.mt = [0] * self.N
        self.mti = self.N + 1
        self.seed(seed)

    def seed(self, seed: int):
        seed &= self.MASK
        self.mt[0] = seed
        for i in range(1, self.N):
            prev = self.mt[i - 1]
            self.mt[i] = (1812433253 * (prev ^ (prev >> 30)) + i) & self.MASK
        self.mti = self.N

    def __call__(self) -> int:
        if self.mti >= self.N:
            mag01 = (0, self.MATRIX_A)
            for i in range(self.N - self.M):
                x = (self.mt[i] & self.UPPER_MASK) | (self.mt[i + 1] & self.LOWER_MASK)
                self.mt[i] = self.mt[i + self.M] ^ (x >> 1) ^ mag01[x & 1]
            for i in range(self.N - self.M, self.N - 1):
                x = (self.mt[i] & self.UPPER_MASK) | (self.mt[i + 1] & self.LOWER_MASK)
                self.mt[i] = self.mt[i + (self.M - self.N)] ^ (x >> 1) ^ mag01[x & 1]
            x = (self.mt[self.N - 1] & self.UPPER_MASK) | (self.mt[0] & self.LOWER_MASK)
            self.mt[self.N - 1] = self.mt[self.M - 1] ^ (x >> 1) ^ mag01[x & 1]
            self.mti = 0

        x = self.mt[self.mti]
        self.mti += 1

        # C++11 std::mt19937 tempering parameters
        x ^= (x >> 11)
        x ^= (x << 7) & 0x9D2C5680
        x ^= (x << 15) & 0xEFC60000
        x ^= (x >> 18)
        return x & self.MASK


class MT19937_64:
    """Exact C++ std::mt19937_64 (64-bit Mersenne Twister) implementation."""
    N = 312
    M = 156
    MATRIX_A = 0xB5026F5AA96619E9
    UPPER_MASK = 0xFFFFFFFF80000000
    LOWER_MASK = 0x7FFFFFFF
    MASK = 0xFFFFFFFFFFFFFFFF

    def __init__(self, seed: int):
        self.mt = [0] * self.N
        self.mti = self.N + 1
        self.seed(seed)

    def seed(self, seed: int):
        seed &= self.MASK
        self.mt[0] = seed
        for i in range(1, self.N):
            prev = self.mt[i - 1]
            self.mt[i] = (6364136223846793005 * (prev ^ (prev >> 62)) + i) & self.MASK
        self.mti = self.N

    def __call__(self) -> int:
        if self.mti >= self.N:
            mag01 = (0, self.MATRIX_A)
            for i in range(self.N - self.M):
                x = (self.mt[i] & self.UPPER_MASK) | (self.mt[i + 1] & self.LOWER_MASK)
                self.mt[i] = self.mt[i + self.M] ^ (x >> 1) ^ mag01[x & 1]
            for i in range(self.N - self.M, self.N - 1):
                x = (self.mt[i] & self.UPPER_MASK) | (self.mt[i + 1] & self.LOWER_MASK)
                self.mt[i] = self.mt[i + (self.M - self.N)] ^ (x >> 1) ^ mag01[x & 1]
            x = (self.mt[self.N - 1] & self.UPPER_MASK) | (self.mt[0] & self.LOWER_MASK)
            self.mt[self.N - 1] = self.mt[self.M - 1] ^ (x >> 1) ^ mag01[x & 1]
            self.mti = 0

        x = self.mt[self.mti]
        self.mti += 1

        # C++11 std::mt19937_64 tempering parameters
        x ^= (x >> 29) & 0x5555555555555555
        x ^= (x << 17) & 0x71D67FFFEDA60000
        x ^= (x << 37) & 0xFFF7EEE000000000
        x ^= (x >> 43)
        return x & self.MASK


def _seed_seq_mt19937(words: list[int]) -> MT19937_32:
    """Exact C++11 std::seed_seq initialization for std::mt19937 (used by Qt 6 QRandomGenerator)."""
    N = 624
    s = len(words)
    state = [0x8B8B8B8B] * N
    m = max(s + 1, N)
    p = 306
    q = 317
    for k in range(m):
        k_mod = k % N
        k_prev = (k - 1) % N
        k_p = (k + p) % N
        k_q = (k + q) % N
        val = state[k_mod] ^ state[k_p] ^ state[k_prev]
        r1 = ((val ^ (val >> 27)) * 1664525) & 0xFFFFFFFF
        if k == 0:
            extra = s
        elif k <= s:
            extra = k_mod + words[k - 1]
        else:
            extra = k_mod
        r2 = (r1 + extra) & 0xFFFFFFFF
        state[k_p] = (state[k_p] + r1) & 0xFFFFFFFF
        state[k_q] = (state[k_q] + r2) & 0xFFFFFFFF
        state[k_mod] = r2
    for k in range(m, m + N):
        k_mod = k % N
        k_prev = (k - 1) % N
        k_p = (k + p) % N
        k_q = (k + q) % N
        val = (state[k_mod] + state[k_p] + state[k_prev]) & 0xFFFFFFFF
        r1 = ((val ^ (val >> 27)) * 1566083941) & 0xFFFFFFFF
        r2 = (r1 - k_mod) & 0xFFFFFFFF
        state[k_p] ^= r1
        state[k_q] ^= r2
        state[k_mod] = r2
    rng = MT19937_32(0)
    rng.mt = state
    rng.mti = N
    return rng


def _uniform_int_libstdcpp(urange: int, rng) -> int:
    max_val = rng.MASK
    scaling = max_val // urange
    past = urange * scaling
    while True:
        ret = rng()
        if ret < past:
            return ret // scaling


def _uniform_int_msvc(upper_inclusive: int, rng) -> int:
    """Exact match for MSVC STL std::uniform_int_distribution<ptrdiff_t>(0, upper_inclusive)."""
    if upper_inclusive <= 0:
        return 0

    mask = (1 << upper_inclusive.bit_length()) - 1
    engine_bits = 32 if rng.MASK == 0xFFFFFFFF else 64

    while True:
        if engine_bits == 32 and upper_inclusive > 0xFFFFFFFF:
            raw = (rng() << 32) | rng()
        else:
            raw = rng()
        val = raw & mask
        if val <= upper_inclusive:
            return val


def _uniform_int_libcxx(upper_inclusive: int, rng) -> int:
    """Exact match for LLVM/Apple Clang/Android NDK libc++ std::uniform_int_distribution(0, upper_inclusive)."""
    if upper_inclusive <= 0:
        return 0

    w = upper_inclusive.bit_length()
    engine_bits = 32 if rng.MASK == 0xFFFFFFFF else 64

    while True:
        if w <= engine_bits:
            val = rng() >> (engine_bits - w)
        else:
            w0 = w // 2
            w1 = w - w0
            hi = rng() >> (engine_bits - w0)
            lo = rng() >> (engine_bits - w1)
            val = (hi << w1) | lo

        if val <= upper_inclusive:
            return val


def cpp_shuffle_mingw(items: list, rng):
    """Exact match for GCC/MinGW libstdc++ std::shuffle (forward + __gen_two_uniform_ints)."""
    n = len(items)
    if n <= 1:
        return

    i = 1
    if (n % 2) == 0:
        if _uniform_int_libstdcpp(2, rng) == 0:
            items[1], items[0] = items[0], items[1]
        i += 1

    while i < n:
        s1 = i + 1
        s2 = i + 2
        res = _uniform_int_libstdcpp(s1 * s2, rng)
        j1 = res // s2
        j2 = res % s2
        items[i], items[j1] = items[j1], items[i]
        items[i + 1], items[j2] = items[j2], items[i + 1]
        i += 2


def cpp_shuffle_msvc(items: list, rng):
    """Exact match for Windows MSVC STL std::shuffle (forward single-step + low-bit mask rejection)."""
    for i in range(1, len(items)):
        j = _uniform_int_msvc(i, rng)
        items[i], items[j] = items[j], items[i]


def cpp_shuffle_libcxx(items: list, rng):
    """Exact match for Apple Clang / Android NDK libc++ std::shuffle (0..n-2 + high-bit mask rejection)."""
    n = len(items)
    for i in range(n - 1):
        j = i + _uniform_int_libcxx(n - 1 - i, rng)
        items[i], items[j] = items[j], items[i]


def cpp_shuffle_classic(items: list, rng):
    """Classic backward Fisher-Yates shuffle with libstdc++ uniform_int_distribution."""
    for i in range(len(items) - 1, 0, -1):
        j = _uniform_int_libstdcpp(i + 1, rng)
        items[i], items[j] = items[j], items[i]


def _qt_bounded_u32(upper: int, rng32: MT19937_32) -> int:
    """Exact match for Qt 6 QRandomGenerator::bounded(quint32 upper) (Lemire's algorithm)."""
    if upper <= 1:
        return 0
    threshold = (0x100000000 - upper) % upper
    while True:
        product = rng32() * upper
        if (product & 0xFFFFFFFF) >= threshold:
            return product >> 32


SHUFFLE_MODES = {
    "mingw": cpp_shuffle_mingw,
    "msvc": cpp_shuffle_msvc,
    "libcxx": cpp_shuffle_libcxx,
    "classic": cpp_shuffle_classic,
}


def parse_letterset_tokens(raw_text: str) -> list[tuple[str, int, int]]:
    """
    Parses inline letterset formats into [(letter, value, count), ...]:
      - Flat triplet list: 'A,1,9,B,3,2,...' or 'A 1 9 B 3 2 ...'
      - Line-by-line triples: 'A 1 9\\nB 3 2' or 'A,1,9\\nB,3,2'
      - Pair shorthand (value defaults to 1): 'A:9,B:2' or 'A=9 B=2'
    """
    cleaned = raw_text.strip()
    if not cleaned:
        raise ValueError("Letterset input is empty.")

    # Support shorthand like "A:9, B:2" or "A=9, B=2"
    if re.search(r"[:=]", cleaned) and not re.search(r"[^,\s:=]+,\s*\d+,\s*\d+", cleaned):
        result = []
        for entry in re.split(r"[,\s]+", cleaned):
            if not entry:
                continue
            char, count_str = re.split(r"[:=]", entry, maxsplit=1)
            result.append((char.strip(), 1, int(count_str)))
        if not result:
            raise ValueError("No valid letter entries found in shorthand letterset.")
        return result

    # Standard Scrabble3D LetterList triplet format: [What, Value, Count, ...]
    tokens = [t for t in re.split(r"[,\s;]+", cleaned) if t]
    if len(tokens) % 3 != 0:
        raise ValueError(
            f"Expected triplets of (letter, value, count), but got {len(tokens)} tokens."
        )

    result = []
    for i in range(0, len(tokens), 3):
        char = tokens[i]
        val = int(tokens[i + 1])
        count = int(tokens[i + 2])
        result.append((char, val, count))
    return result


def load_letterset_from_file(file_path: str) -> list[tuple[str, int, int]]:
    """
    Reads a custom letterset from:
      1. Scrabble3D .dic files ([Header] Letters=/Values=/Counts= + [Replace] digraphs)
      2. INI/config files containing cbLetterSetData="...", LetterList=... or LetterSet=...
      3. Plain text files with (letter, value, count) triplets
    """
    path = Path(file_path)
    raw_bytes = path.read_bytes()
    try:
        text = raw_bytes.decode("utf-8-sig")
    except UnicodeDecodeError:
        text = raw_bytes.decode("latin-1")

    kv_map: dict[str, str] = {}
    replace_map: dict[str, str] = {}
    plain_lines: list[str] = []
    current_section = ""

    for line in text.splitlines():
        stripped = line.strip()
        if not stripped or stripped.startswith(("#", ";")):
            continue
        if stripped.startswith("[") and stripped.endswith("]"):
            current_section = stripped[1:-1].strip().lower()
            # Stop immediately once past [Header] and [Replace] in a .dic file
            if current_section in ("categories", "words"):
                break
            continue
        if "=" in stripped:
            key, val = stripped.split("=", 1)
            clean_key = key.strip()
            clean_val = val.strip().strip('"').strip("'")
            if current_section == "replace":
                replace_map[clean_key] = clean_val
            else:
                kv_map[clean_key.lower()] = clean_val
        else:
            plain_lines.append(stripped)

    # Case 1: .dic file [Header] with Letters=..., Values=..., Counts=... (+ optional [Replace])
    if "letters" in kv_map and "counts" in kv_map:
        raw_letters = [t.strip() for t in kv_map["letters"].split(",") if t.strip()]
        letters = [replace_map.get(ch, ch) for ch in raw_letters]
        counts = [int(t.strip()) for t in kv_map["counts"].split(",") if t.strip()]
        if "values" in kv_map:
            values = [int(t.strip()) for t in kv_map["values"].split(",") if t.strip()]
        else:
            values = [1] * len(letters)

        if not (len(letters) == len(values) == len(counts)):
            raise ValueError(
                f"Mismatched .dic lengths: Letters={len(letters)}, Values={len(values)}, Counts={len(counts)}"
            )
        return list(zip(letters, values, counts))

    # Case 2: INI/config file with cbLetterSetData="...", LetterList=... or LetterSet=...
    for key in ("cblettersetdata", "letterlist", "letterset"):
        if key in kv_map:
            return parse_letterset_tokens(kv_map[key])

    # Case 3: Plain text triplet file
    if plain_lines:
        return parse_letterset_tokens(" ".join(plain_lines))

    raise ValueError(f"Could not find a valid letterset definition in '{file_path}'.")


def print_full_draw_sequence(
    seed: int,
    letter_distribution: list[tuple[str, int, int]],
    bits: int = 32,
    shuffle_mode: str = "mingw",
    num_randoms: int = 0,
    num_jokers: int = 2,
    num_players: int = 2,
    rack_size: int = 7,
    random_sequence: bool = False,
    player_names: list[str] | None = None,
    random_mode: str = "bag",
    random_rng: str = "qt32",
):
    rng_cls = MT19937_32 if bits == 32 else MT19937_64
    shuffle_fn = SHUFFLE_MODES[shuffle_mode]

    if random_sequence and player_names:
        players = list(player_names)
        shuffle_fn(players, rng_cls(seed))
    else:
        players = list(player_names) if player_names else [f"Player {i + 1}" for i in range(num_players)]

    bag = []
    for char, _val, count in letter_distribution:
        bag.extend([char] * count)

    # Matches QRandomGenerator64 rand(static_cast<quint64>(m_nSeed)) in startNewGame()
    added_randoms = []
    if num_randoms > 0:
        lo32 = seed & 0xFFFFFFFF
        hi32 = (seed >> 32) & 0xFFFFFFFF
        builders = {
            "qt32": lambda: (lambda u, r=_seed_seq_mt19937([lo32]): _qt_bounded_u32(u, r)),
            "qt64": lambda: (lambda u, r=_seed_seq_mt19937([lo32] if hi32 == 0 else [lo32, hi32]): _qt_bounded_u32(u, r)),
            "std32": lambda: (lambda u, r=MT19937_32(seed): _uniform_int_libstdcpp(u, r)),
            "std64": lambda: (lambda u, r=MT19937_64(seed): _uniform_int_libstdcpp(u, r)),
            "raw32": lambda: (lambda u, r=MT19937_32(seed): _qt_bounded_u32(u, r)),
            "raw64": lambda: (lambda u, r=MT19937_64(seed): _qt_bounded_u32(u, lambda: r() & 0xFFFFFFFF)),
        }
        pick_idx = builders[random_rng]()

        if random_mode == "bag" and bag:
            pool_size = len(bag)
            for _ in range(num_randoms):
                pick = bag[pick_idx(pool_size)]
                bag.append(pick)
                added_randoms.append(pick)
        elif letter_distribution:
            entry_total = len(letter_distribution)
            for _ in range(num_randoms):
                pick = letter_distribution[pick_idx(entry_total)][0]
                bag.append(pick)
                added_randoms.append(pick)

    bag.extend(["?"] * num_jokers)

    rng = rng_cls(seed)
    shuffle_fn(bag, rng)

    total_tiles = len(bag)
    has_digraphs = any(len(tile) > 1 for tile in bag)
    bag_separator = " " if has_digraphs else ""

    print(
        f"Engine: std::mt19937{'_64' if bits == 64 else ''} | "
        f"Shuffle: {shuffle_mode} | Seed: {seed} | Total tiles: {total_tiles}"
    )
    if added_randoms:
        print(f"Added random letters ({num_randoms}): {' '.join(added_randoms)}")
    print(f"Full shuffled bag order (1 -> {total_tiles}):")
    print(bag_separator.join(bag))
    print("-" * 60)

    idx = 0
    for p in players:
        rack = bag[idx : idx + rack_size]
        print(f"Initial Rack [{p}] (draws {idx + 1}..{idx + len(rack)}): {' '.join(rack)}")
        idx += len(rack)
'''
    print("-" * 60)
    print(f"Remaining draw sequence ({total_tiles - idx} tiles):")
    for draw_num in range(idx, total_tiles):
        print(f"Draw #{draw_num + 1:3d}: {bag[draw_num]}")
'''


ENGLISH_TILES = [
    ("A", 1, 9), ("B", 3, 2), ("C", 3, 2), ("D", 2, 4), ("E", 1, 12),
    ("F", 4, 2), ("G", 2, 3), ("H", 4, 2), ("I", 1, 9), ("J", 8, 1),
    ("K", 5, 1), ("L", 1, 4), ("M", 3, 2), ("N", 1, 6), ("O", 1, 8),
    ("P", 3, 2), ("Q", 10, 1), ("R", 1, 6), ("S", 1, 4), ("T", 1, 6),
    ("U", 1, 4), ("V", 4, 2), ("W", 4, 2), ("X", 8, 1), ("Y", 4, 2),
    ("Z", 10, 1),
]

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Predict Scrabble3D tile draw order from a seed.")
    parser.add_argument("seed", type=int, help="Integer seed shown in the status bar")
    parser.add_argument("-b", "--bits", type=int, choices=[32, 64], default=32,
                        help="Mersenne Twister variant: 32 (std::mt19937, default) or 64 (std::mt19937_64)")
    parser.add_argument("-m", "--shuffle-mode", choices=["mingw", "msvc", "libcxx", "classic"], default="mingw",
                        help="Shuffle algorithm: 'mingw' (GCC/MinGW libstdc++, default), 'msvc' (Windows MSVC STL), "
                        "'libcxx' (Apple Clang / Android NDK libc++) or 'classic' (backward Fisher-Yates)")
    parser.add_argument("-p", "--players", nargs="+", default=["Player 1", "Player 2"],
                        help="Player names in order, or a player count (e.g. -p 2) (default: Player 1 Player 2)")
    parser.add_argument("-s", "--rack-size", type=int, default=7, help="Number of tiles per rack (default: 7)")
    parser.add_argument("-n", "--random-letters", type=int, default=0,
                        help="Number of random letters added from bag (NumberOfRandomLetters, default: 0)")
    parser.add_argument("-j", "--jokers", type=int, default=2, help="Number of jokers in the bag (default: 2)")
    parser.add_argument("-q", "--random-sequence", action="store_true", help="Shuffle player turn order using seed")
    parser.add_argument("-r", "--random-mode", choices=["entries", "bag"], default="bag",
                        help="Random letter source: 'entries' (uniform across distribution rows, includes zero-count) or 'bag' (legacy weighted bag)")
    parser.add_argument("-g", "--random-rng", choices=["qt32", "qt64", "std32", "std64", "raw32", "raw64"], default="qt32",
                        help="PRNG for random letters: "
                        "'qt32' (QRandomGenerator::bounded, upstream default), "
                        "'qt64' (QRandomGenerator64::bounded), "
                        "'std32' (std::mt19937 + uniform_int_distribution), "
                        "'std64' (std::mt19937_64 + uniform_int_distribution), "
                        "'raw32' (raw std::mt19937 + Lemire bounded) or "
                        "'raw64' (raw std::mt19937_64 low-32 + Lemire bounded)")

    letter_group = parser.add_mutually_exclusive_group()
    letter_group.add_argument(
        "-l",
        "--letterset",
        type=str,
        help="Custom letterset string: Scrabble3D triplets 'A,1,9,B,3,2,...' or shorthand 'A:9,B:2,...'",
    )
    letter_group.add_argument(
        "-f",
        "--letterset-file",
        type=str,
        help="Path to a .dic file (Letters=/Values=/Counts=), INI file (cbLetterSetData=/LetterList=/LetterSet=) or triplet file",
    )

    args = parser.parse_args()

    if len(args.players) == 1 and args.players[0].isdigit() and int(args.players[0]) >= 1:
        player_list = [f"Player {i + 1}" for i in range(int(args.players[0]))]
    else:
        player_list = args.players

    if args.letterset:
        tiles = parse_letterset_tokens(args.letterset)
    elif args.letterset_file:
        tiles = load_letterset_from_file(args.letterset_file)
    else:
        tiles = ENGLISH_TILES

    print_full_draw_sequence(
        seed=args.seed,
        letter_distribution=tiles,
        bits=args.bits,
        shuffle_mode=args.shuffle_mode,
        num_randoms=args.random_letters,
        num_jokers=args.jokers,
        num_players=len(player_list),
        rack_size=args.rack_size,
        random_sequence=args.random_sequence,
        player_names=player_list,
        random_mode=args.random_mode,
        random_rng=args.random_rng
    )