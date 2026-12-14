#!/usr/bin/env python3
"""Read-only D1 Eclip clock and one-shot model, plus reference PIG inventory."""
import argparse
import hashlib
from pathlib import Path
import struct

from audit_d1_assets import archive_entries

REFERENCE = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'
START, STRIDE = 28656, 130
MAX_FRAME = 65536 // 5
INT_MAX = (1 << 31) - 1


def step(s, k, d, n, delta, active):
    """Mathematical normal-clock model; active means an owned one-shot."""
    assert 1 <= d <= INT_MAX and 0 <= s <= d and 0 <= k < n <= 30
    assert 0 <= delta <= MAX_FRAME
    q = max(0, (delta - s + d - 1) // d)
    return s - delta + q*d, (k+q) % n, active and q >= n-k, q


def loop(s, k, d, n, delta, active):
    """Independent direct iteration of the clock and ownership transition."""
    s -= delta
    completions = q = 0
    while s < 0:
        s += d
        k += 1
        q += 1
        if k == n:
            if active:
                completions += 1
                active = False
            k = 0
    assert completions <= 1
    return s, k, bool(completions), q


def self_test():
    comparisons = 0
    for d in (1, 2, 3, 7, 31):
        for s in range(d+1):
            for n in (1, 2, 5, 30):
                for k in range(n):
                    for delta in (0, 1, s, s+1, 2*d, 31):
                        for active in (False, True):
                            result = step(s, k, d, n, delta, active)
                            assert result == loop(s, k, d, n, delta, active)
                            assert 0 <= result[0] <= d and result[3] <= delta
                            comparisons += 1
    for d in (1, 2, MAX_FRAME, INT_MAX):
        for s in (0, d):
            for n in (1, 30):
                for k in (0, n-1):
                    result = step(s, k, d, n, MAX_FRAME, True)
                    assert result == loop(s, k, d, n, MAX_FRAME, True)
                    assert 0 <= result[0] <= d and result[3] <= MAX_FRAME
                    comparisons += 1
    # Fresh one-shot with d=5, n=4: equality does not wrap.
    assert step(5, 0, 5, 4, 20, True) == (0, 3, False, 3)
    assert step(0, 3, 5, 4, 1, True) == (4, 0, True, 1)
    # Multiple wraps in one call still complete an owned one-shot once.
    assert step(1, 0, 1, 2, 10, True) == (0, 1, True, 9)
    assert step(1, 0, 1, 2, 10, False) == (0, 1, False, 9)
    print(f'{comparisons} loop comparisons; 4 explicit completion cases passed')


def inspect(data):
    count, = struct.unpack_from('<I', data, START-4)
    textures, = struct.unpack_from('<I', data, 4)
    if not (count <= 60 and textures <= 800 and len(data) >= START+60*STRIDE):
        raise ValueError('invalid table bounds')
    direct, targets = [], set()
    for i in range(count):
        o = START+i*STRIDE
        n, d = struct.unpack_from('<ii', data, o+4)
        timer, k, wall, obj, flags = struct.unpack_from('<iihhi', data, o+82)
        if wall != -1 or obj != -1:
            assert 1 <= d <= INT_MAX and 0 <= k < n <= 30
            direct.append((n, d, timer, k, flags))
    for t in range(textures):
        source, = struct.unpack_from('<i', data, 1608+26*t+22)
        if source == -1:
            continue
        assert 0 <= source < count
        o = START+source*STRIDE
        final, _, target = struct.unpack_from('<iii', data, o+102)
        if final != -1 and target != -1:
            assert 0 <= target < count
            targets.add(target)
    print(f'direct effects: {len(direct)}; distinct one-shot targets: {len(targets)}')
    print(f'direct duration range: {min(x[1] for x in direct)}..{max(x[1] for x in direct)}')
    print(f'raw timer differs from duration: {sum(x[2] != x[1] for x in direct)}')
    print(f'raw negative timers: {sum(x[2] < 0 for x in direct)}')
    print(f'worst normal-frame advances (per direct clip): {max((MAX_FRAME+x[1]-1)//x[1] for x in direct)}')
    lengths = []
    for i in sorted(targets):
        o = START+i*STRIDE
        n, d = struct.unpack_from('<ii', data, o+4)
        assert 1 <= n <= 30 and d > 0
        lengths.append(n*d)
    if lengths:
        print(f'one-shot n*d range (raw): {min(lengths)}..{max(lengths)}')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('archive', nargs='?', type=Path)
    p.add_argument('--self-test', action='store_true')
    args = p.parse_args()
    if args.self_test:
        self_test()
    if args.archive:
        before = hashlib.sha256(args.archive.read_bytes()).digest()
        matches = 0
        for _, data in archive_entries(args.archive, lambda n: n.lower().endswith('.pig')):
            if hashlib.sha256(data).hexdigest() != REFERENCE:
                continue
            matches += 1
            if matches == 1:
                inspect(data)
        assert matches and hashlib.sha256(args.archive.read_bytes()).digest() == before
        print(f'{matches} matching occurrences; archive SHA-256 unchanged')
    elif not args.self_test:
        p.error('provide archive or --self-test')


if __name__ == '__main__':
    main()
