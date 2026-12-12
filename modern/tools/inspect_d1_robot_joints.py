#!/usr/bin/env python3
"""Read-only inventory of packed DOS Registered robot animation metadata."""
import argparse
from collections import Counter
import hashlib
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

ROBOTS, JOINTS, MODELS = 38440, 53024, 61750


def parent_path(data, model, start, count):
    """Return the nonroot nodes visited, or None for a bad chain."""
    at = MODELS + 4 + 734 * model + 452
    seen = set()
    while start != 0:
        if not 0 <= start < count or start in seen:
            return None
        seen.add(start)
        start = data[at + start]
    return seen


def inspect(data, active_only=False):
    def i32(at):
        return struct.unpack_from('<i', data, at)[0]

    def count(at, capacity):
        n = i32(at)
        if not 0 <= n <= capacity:
            raise ValueError('invalid count at byte ' + str(at))
        return n

    if len(data) < MODELS + 4:
        raise ValueError('truncated fixed tables')
    end = i32(0)
    nr, nj, nm = count(ROBOTS, 30), count(JOINTS, 600), count(MODELS, 85)
    if not MODELS + 4 + 734 * nm <= end <= len(data) - 8:
        raise ValueError('model descriptors outside metadata')
    submodels = [i32(MODELS + 4 + 734 * i) for i in range(nm)]
    if any(not 1 <= n <= 10 for n in submodels):
        raise ValueError('invalid model submodel count')
    totals = Counter(robots=nr, declared_joints=nj, models=nm)
    findings = Counter()
    visited = set()
    for robot in range(nr):
        at = ROBOTS + 4 + 486 * robot
        model, guns = struct.unpack_from('<ii', data, at)
        if not 0 <= guns <= 8:
            findings['gun count outside physical capacity'] += 1
            continue
        totals['guns=' + str(guns)] += 1
        if active_only and guns == 0:
            continue
        if not 0 <= model < nm:
            findings['robot model outside declared table'] += 1
        for gun in range(guns):
            sub = data[at + 104 + gun]
            if sub >= 10:
                findings['gun submodel outside physical capacity'] += 1
            elif 0 <= model < nm and sub >= submodels[model]:
                findings['gun submodel outside robot model'] += 1
            elif 0 <= model < nm:
                chain = parent_path(data, model, sub, submodels[model])
                if chain is None:
                    findings['invalid gun parent chain'] += 1
                else:
                    totals['gun chain depth=' + str(len(chain))] += 1
                    visited.update((model, node) for node in chain)
        # Inventory body group even for zero-gun types; normal AI animation
        # skips those types. Other consumers need separate review.
        for group in range(guns + 1):
            for state in range(5):
                n, offset = struct.unpack_from('<hh', data, at + 302 + 4 * (5 * group + state))
                totals['lists'] += 1
                if n == 0:
                    totals['empty lists'] += 1
                if n < 0 or offset < 0 or offset > 600 or n > 600 - offset:
                    findings['list outside physical joint table'] += 1
                    continue
                if not active_only and (offset > nj or n > nj - offset):
                    findings['list outside declared joint table'] += 1
                for j in range(offset, offset + n):
                    joint, = struct.unpack_from('<h', data, JOINTS + 4 + 8 * j)
                    totals['joint references'] += 1
                    if not 0 <= joint < 10:
                        findings['joint outside physical angle array'] += 1
                    elif 0 <= model < nm and joint >= submodels[model]:
                        findings['joint outside robot model'] += 1
    totals['distinct parent links'] = len(visited)
    return totals, findings


def compatible(data):
    # The C89 check ignores zero-gun lists and does not enforce declared
    # joint count. Check every reference independently, not a per-model max.
    return not inspect(data, active_only=True)[1]


class Tests(unittest.TestCase):
    def fixture(self):
        data = bytearray(MODELS + 4 + 734 + 8)
        for at, value in ((0, len(data)-8), (ROBOTS, 1), (JOINTS, 1),
                          (MODELS, 1), (MODELS+4, 2)):
            struct.pack_into('<i', data, at, value)
        struct.pack_into('<ii', data, ROBOTS+4, 0, 1)
        data[ROBOTS+4+104] = 1
        struct.pack_into('<hh', data, ROBOTS+4+302, 1, 0)
        struct.pack_into('<h', data, JOINTS+4, 1)
        return data

    def test_valid(self):
        totals, findings = inspect(self.fixture())
        self.assertFalse(findings)
        self.assertEqual((totals['lists'], totals['joint references']), (10, 1))

    def test_gun_count(self):
        data = self.fixture()
        for value in (-1, 9):
            struct.pack_into('<i', data, ROBOTS+8, value)
            self.assertEqual(inspect(data)[1]['gun count outside physical capacity'], 1)

    def test_gun_submodel(self):
        data = self.fixture()
        for value, label in ((2, 'gun submodel outside robot model'),
                             (10, 'gun submodel outside physical capacity')):
            data[ROBOTS+4+104] = value
            self.assertEqual(inspect(data)[1][label], 1)

    def test_lists(self):
        data = self.fixture()
        for n, offset in ((-1, 0), (1, -1), (1, 600), (0, 601)):
            struct.pack_into('<hh', data, ROBOTS+4+302, n, offset)
            self.assertEqual(inspect(data)[1]['list outside physical joint table'], 1)
        struct.pack_into('<hh', data, ROBOTS+4+302, 0, 600)
        self.assertEqual(inspect(data)[1], {'list outside declared joint table': 1})
        struct.pack_into('<hh', data, ROBOTS+4+302, 0, 1)
        self.assertFalse(inspect(data)[1])

    def test_joint(self):
        data = self.fixture()
        for value, label in ((-1, 'joint outside physical angle array'),
                             (10, 'joint outside physical angle array'),
                             (2, 'joint outside robot model')):
            struct.pack_into('<h', data, JOINTS+4, value)
            self.assertEqual(inspect(data)[1][label], 1)

    def test_inactive_slots(self):
        data = self.fixture()
        struct.pack_into('<hh', data, ROBOTS+4+302+40, -1, -1)
        self.assertFalse(inspect(data)[1])

    def test_truncated(self):
        with self.assertRaises(ValueError):
            inspect(self.fixture()[:-9])

    def test_zero_guns(self):
        data = self.fixture()
        struct.pack_into('<i', data, ROBOTS+8, 0)
        self.assertEqual(inspect(data)[0]['lists'], 5)


    def test_active_model_scope(self):
        data = self.fixture()
        struct.pack_into('<ii', data, ROBOTS+4, -1, 0)
        struct.pack_into('<hh', data, ROBOTS+4+302, -1, -1)
        self.assertTrue(compatible(data))
        struct.pack_into('<i', data, ROBOTS+8, 1)
        self.assertFalse(compatible(data))

    def test_active_model_boundary(self):
        data = self.fixture()
        self.assertTrue(compatible(data))
        struct.pack_into('<h', data, JOINTS+4, 2)
        self.assertFalse(compatible(data))
        struct.pack_into('<i', data, MODELS+4, 3)
        self.assertTrue(compatible(data))
        struct.pack_into('<i', data, ROBOTS+4, 1)
        self.assertFalse(compatible(data))

    def test_shared_model(self):
        data = self.fixture()
        struct.pack_into('<i', data, ROBOTS, 2)
        at = ROBOTS+4+486
        struct.pack_into('<ii', data, at, 0, 1)
        data[at+104] = 2
        self.assertFalse(compatible(data))
        struct.pack_into('<i', data, MODELS+4, 3)
        self.assertTrue(compatible(data))


    def test_parent_chain(self):
        data = self.fixture()
        at = MODELS+4+452
        struct.pack_into('<i', data, MODELS+4, 4)
        data[ROBOTS+4+104] = 3
        data[at:at+4] = bytes((255, 0, 1, 2))
        self.assertTrue(compatible(data))
        self.assertEqual(parent_path(data, 0, 3, 4), {1, 2, 3})
        for bad in (1, 3, 4, 255):
            data[at+1] = bad
            self.assertFalse(compatible(data))
        data[ROBOTS+4+104] = 0
        self.assertTrue(compatible(data))

    def test_parent_shared_model(self):
        data = self.fixture()
        at = MODELS+4+452
        data[ROBOTS+4+104] = 0
        data[at+1] = 1
        self.assertTrue(compatible(data))
        struct.pack_into('<i', data, ROBOTS, 2)
        second = ROBOTS+4+486
        struct.pack_into('<ii', data, second, 0, 1)
        data[second+104] = 1
        self.assertFalse(compatible(data))


REFERENCE_SHA256 = '093f9cc029200e9d71d5e14f2f06e5e876a658dd64dc664d6911c5d24d7b64fe'


def verify_capacity(data, executable):
    """Exercise the C89 reader on isolated copies of the known reference."""
    if hashlib.sha256(data).hexdigest() != REFERENCE_SHA256:
        raise ValueError('capacity matrix requires the known reference PIG')
    totals = Counter()
    with tempfile.TemporaryDirectory() as directory:
        target = Path(directory) / 'reference.pig'

        def check(blob, accepted, label):
            target.write_bytes(blob)
            result = subprocess.run([str(executable.resolve()), str(target)],
                                    capture_output=True, check=False)
            if result.returncode != (0 if accepted else 1) or target.read_bytes() != blob:
                raise ValueError(f'capacity matrix: {label}, exit {result.returncode}')
            totals['accepted' if accepted else 'rejected'] += 1

        def trial(at, fmt, values, accepted, label):
            changed = bytearray(data)
            struct.pack_into(fmt, changed, at, *values)
            check(changed, accepted and compatible(changed), label)

        check(data, True, 'original')
        nr, = struct.unpack_from('<i', data, ROBOTS)
        for i in range(nr):
            at = ROBOTS + 4 + 486 * i
            guns, = struct.unpack_from('<i', data, at + 4)
            for value in (-1, 9, 0):
                trial(at + 4, '<i', (value,), value == 0, 'gun count')
            if guns:
                for value in (9, 10, 255):
                    trial(at + 104, '<B', (value,), value == 9, 'gun submodel')
                # Last animation state of the body group, including the
                # physical one-past-end case for an empty list.
                loc = at + 302 + 4 * (5 * guns + 4)
                for n, offset, accepted in ((0, 600, True), (1, 599, True),
                                             (1, 600, False), (0, 601, False),
                                             (-1, 0, False), (1, -1, False)):
                    trial(loc, '<hh', (n, offset), accepted, 'body list')
            else:
                trial(at + 302, '<hh', (-1, -1), True, 'zero-gun body list')
        if nr < 30:
            trial(ROBOTS + 4 + 486 * nr + 4, '<i', (-1,), True, 'unused robot')
    print('C89 capacity matrix (including original):', dict(sorted(totals.items())))


def verify_joint_indices(data, executable):
    """Independently mark active list references, then mutate isolated copies."""
    if hashlib.sha256(data).hexdigest() != REFERENCE_SHA256:
        raise ValueError('joint matrix requires the known reference PIG')
    used, samples = set(), set()
    nr, = struct.unpack_from('<i', data, ROBOTS)
    for robot in range(nr):
        at = ROBOTS + 4 + 486 * robot
        guns, = struct.unpack_from('<i', data, at + 4)
        if not guns:
            continue
        refs = set()
        for group in range(guns + 1):
            for state in range(5):
                n, offset = struct.unpack_from('<hh', data, at + 302 + 4 * (5 * group + state))
                if not 0 <= offset <= 600 or not 0 <= n <= 600 - offset:
                    raise ValueError('invalid reference list')
                refs.update(range(offset, offset + n))
        used.update(refs)
        if refs:
            samples.update((min(refs), max(refs)))
    unused = set(range(600)) - used
    if not used or not unused:
        raise ValueError('reference lacks used or unused joint records')
    samples.update(i for i in (0, 7, 8, 599) if i in used)
    totals = Counter()
    with tempfile.TemporaryDirectory() as directory:
        target = Path(directory) / 'reference.pig'
        for j in sorted(samples | {min(unused), max(unused)}):
            for value in (0, 9, 10, 65535):
                changed = bytearray(data)
                struct.pack_into('<H', changed, JOINTS + 4 + 8*j, value)
                target.write_bytes(changed)
                expected = 0 if (j not in used or value < 10) and compatible(changed) else 1
                result = subprocess.run([str(executable.resolve()), str(target)],
                                        capture_output=True, check=False)
                if result.returncode != expected or target.read_bytes() != changed:
                    raise ValueError(f'joint matrix: slot {j}, value {value}, exit {result.returncode}')
                totals['accepted' if expected == 0 else 'rejected'] += 1
    print('Joint references (unique):', len(used), 'unused:', len(unused))
    print('Joint matrix sampled used slots:', len(samples), 'unused slots: 2')
    print('C89 joint index matrix:', dict(sorted(totals.items())))


def verify_models(data, executable):
    """Check actual model table boundaries and shared model requirements."""
    if hashlib.sha256(data).hexdigest() != REFERENCE_SHA256 or not compatible(data):
        raise ValueError('model matrix requires the known compatible reference PIG')
    nr, = struct.unpack_from('<i', data, ROBOTS)
    nm, = struct.unpack_from('<i', data, MODELS)
    models = set()
    totals = Counter()
    with tempfile.TemporaryDirectory() as directory:
        target = Path(directory) / 'reference.pig'

        def trial(at, fmt, value, expected=None):
            changed = bytearray(data)
            struct.pack_into(fmt, changed, at, value)
            accepted = compatible(changed)
            if expected is not None and accepted != expected:
                raise ValueError('independent model boundary expectation differs')
            target.write_bytes(changed)
            result = subprocess.run([str(executable.resolve()), str(target)],
                                    capture_output=True, check=False)
            if result.returncode != (0 if accepted else 1) or target.read_bytes() != changed:
                raise ValueError(f'model matrix: offset {at}, value {value}, exit {result.returncode}')
            totals['accepted' if accepted else 'rejected'] += 1

        for robot in range(nr):
            at = ROBOTS + 4 + 486 * robot
            model, guns = struct.unpack_from('<ii', data, at)
            if not guns:
                trial(at, '<i', -1, True)
                continue
            models.add(model)
            count, = struct.unpack_from('<i', data, MODELS + 4 + 734 * model)
            for value in (-1, nm, 85):
                trial(at, '<i', value, False)
            trial(at, '<i', model, True)
            trial(at + 104, '<B', count - 1)
            trial(at + 104, '<B', count, False)
        for model in sorted(models):
            for count in range(1, 11):
                trial(MODELS + 4 + 734 * model, '<i', count)
    print('Distinct active robot models:', len(models))
    print('C89 model bounds matrix:', dict(sorted(totals.items())))


def verify_parents(data, executable):
    """Mutate each reached parent edge, root bytes and unrelated nodes."""
    if hashlib.sha256(data).hexdigest() != REFERENCE_SHA256 or not compatible(data):
        raise ValueError('parent matrix requires the known compatible reference PIG')
    nr, = struct.unpack_from('<i', data, ROBOTS)
    reached = {}
    totals = Counter()
    for robot in range(nr):
        at = ROBOTS + 4 + 486 * robot
        model, guns = struct.unpack_from('<ii', data, at)
        if not guns:
            continue
        count, = struct.unpack_from('<i', data, MODELS+4+734*model)
        nodes = reached.setdefault(model, set())
        for start in data[at+104:at+104+guns]:
            nodes.update(parent_path(data, model, start, count))
    with tempfile.TemporaryDirectory() as directory:
        target = Path(directory) / 'reference.pig'

        def trial(at, value, accepted):
            changed = bytearray(data)
            changed[at] = value
            if compatible(changed) != accepted:
                raise ValueError('independent parent expectation differs')
            target.write_bytes(changed)
            result = subprocess.run([str(executable.resolve()), str(target)],
                                    capture_output=True, check=False)
            if result.returncode != (0 if accepted else 1) or target.read_bytes() != changed:
                raise ValueError(f'parent matrix: offset {at}, value {value}, exit {result.returncode}')
            totals['accepted' if accepted else 'rejected'] += 1

        for model, nodes in sorted(reached.items()):
            at = MODELS+4+734*model
            count, = struct.unpack_from('<i', data, at)
            at += 452
            trial(at, 255, True)
            for node in sorted(nodes):
                for value, accepted in ((0, True), (node, False), (count, False), (255, False)):
                    trial(at+node, value, accepted)
                parent = data[at+node]
                if parent:
                    trial(at+parent, node, False)
            for node in sorted(set(range(1, count)) - nodes):
                trial(at+node, 255, True)
    print('C89 gun parent matrix:', dict(sorted(totals.items())))


def inspect_archive(path, executable=None):
    from audit_d1_assets import archive_entries
    before = hashlib.sha256(path.read_bytes()).hexdigest()
    fingerprints = Counter()
    result = None
    for _, data in archive_entries(path, lambda name: name.lower().endswith('.pig')):
        digest = hashlib.sha256(data).hexdigest()
        fingerprints[digest] += 1
        if digest == REFERENCE_SHA256 and result is None:
            result = inspect(data)
            if executable is not None:
                verify_capacity(data, executable)
                verify_joint_indices(data, executable)
                verify_models(data, executable)
                verify_parents(data, executable)
    if hashlib.sha256(path.read_bytes()).hexdigest() != before:
        raise ValueError('archive changed')
    print('Archive SHA-256:', before)
    print('PIG occurrences:', sum(fingerprints.values()))
    print('Distinct PIG fingerprints:', len(fingerprints))
    print('Reference PIG occurrences:', fingerprints[REFERENCE_SHA256])
    if result is None:
        raise ValueError('reference PIG fingerprint not found')
    print('Inventory:', dict(sorted(result[0].items())))
    print('Findings (diagnostic only):', dict(sorted(result[1].items())))
    return 0


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('pig', type=Path, nargs='?')
    p.add_argument('--self-test', action='store_true')
    p.add_argument('--archive', type=Path)
    p.add_argument('--executable', type=Path, help='matching C89 PIG test executable')
    args = p.parse_args()
    if args.self_test:
        return 0 if unittest.TextTestRunner().run(unittest.defaultTestLoader.loadTestsFromTestCase(Tests)).wasSuccessful() else 1
    if args.archive is not None:
        if args.pig is not None:
            p.error('choose a PIG or an archive')
        return inspect_archive(args.archive, args.executable)
    if args.pig is None:
        p.error('supply a private PIG or --self-test')
    data = args.pig.read_bytes()
    totals, findings = inspect(data)
    if args.executable is not None:
        verify_capacity(data, args.executable)
        verify_joint_indices(data, args.executable)
        verify_models(data, args.executable)
        verify_parents(data, args.executable)
    digest = hashlib.sha256(data).hexdigest()
    if hashlib.sha256(args.pig.read_bytes()).hexdigest() != digest:
        raise ValueError('input changed')
    print('SHA-256:', digest)
    print('Inventory:', dict(sorted(totals.items())))
    print('Findings (diagnostic only):', dict(sorted(findings.items())))
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
