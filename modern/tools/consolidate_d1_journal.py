#!/usr/bin/env python3
"""One-time PR #158 documentation consolidation, or check the merged layout.

Run --apply in a checkout containing the original eight supplements.
The default is a read-only check of the consolidated Markdown layout.
No original game data or private reference material is needed.
"""
import argparse
from pathlib import Path
import re

HANDOFF = 'docs/project-handoff.md'
JOURNAL = 'docs/research/DESCENT_TECHNIK_UND_MATHEMATIK.md'
NUMBERS = range(155, 159)
SUPPLEMENTS = {
    **{f'docs/project-handoff-pr{i}.md': (HANDOFF, i) for i in NUMBERS},
    **{f'docs/research/DESCENT_TECHNIK_UND_MATHEMATIK_PR{i}.md': (JOURNAL, i)
       for i in NUMBERS},
}
OLD_LINK = re.compile(r'(project-handoff-pr|DESCENT_TECHNIK_UND_MATHEMATIK_PR)(15[5-8])\.md\b')


def relink(content):
    def target(match):
        name = ('project-handoff.md' if match[1] == 'project-handoff-pr'
                else 'DESCENT_TECHNIK_UND_MATHEMATIK.md')
        return f'{name}#pr-{match[2]}'
    return OLD_LINK.sub(target, content)


def section(text, number, handoff):
    lines = text.splitlines()
    assert lines[0].startswith('# ')
    title = lines[0][2:]
    body = '\n'.join(lines[1:]).strip()
    if handoff:
        # Remove standalone-document framing; keep the historical CI
        # statement and all technical observations.
        body = re.sub(
            r'^Supplement to \[project handoff\]\(project-handoff\.md\), following ',
            'Following ', body)
        body = re.sub(
            r'^Supplement to \[project handoff\]\(project-handoff\.md\) and\n'
            r'\[#15[5-7]\]\(project-handoff-pr15[5-7]\.md\)\. ', '', body)
    else:
        body = re.sub(
            r'^Fortsetzung des \[Forschungsberichts\]\(DESCENT_TECHNIK_UND_MATHEMATIK\.md\)\n'
            r'nach \[PR #15[5-7]\]\(DESCENT_TECHNIK_UND_MATHEMATIK_PR15[5-7]\.md\)\.\n',
            '', body)
        body = body.replace(
            'Fortsetzung von [Descent – Technik und Mathematik der Engine](DESCENT_TECHNIK_UND_MATHEMATIK.md). '
            'Dieser eigenständige Abschnitt ergänzt den Forschungsbericht; die historischen Dokumente bleiben unverändert.\n\n',
            '')
        # Existing second-level supplement headings become subsections.
        body = re.sub(r'^(#{2,5})(?= )', r'\1#', body, flags=re.M)
    body = re.sub(r'\n\n(?:Next increment:|Continued in|Fortsetzung:) \[[^\n]+\]'
                  r'\([^\n]+\.md\)\.\s*$', '', body)
    anchor = f'<a name="pr-{number}"></a>'
    heading = '###' if handoff else '##'
    # Keep the previous title and all substantive text, only adapt links,
    # heading levels and redundant standalone-document navigation.
    return relink(f'{anchor}\n\n{heading} {title}\n\n{body.strip()}\n')


def assemble(root):
    changed = {}
    for canonical in (HANDOFF, JOURNAL):
        text = (root/canonical).read_text(encoding='utf-8')
        parts = [section((root/path).read_text(encoding='utf-8'), i, canonical == HANDOFF)
                 for path,(dest,i) in SUPPLEMENTS.items() if dest == canonical]
        if canonical == HANDOFF:
            text = text.replace('Last review:\n2026-12-12;', 'Last review:\n2026-12-15;', 1)
            checkpoint = (
                '**Latest checkpoint — [PR #158](#pr-158):** Scheduled polygon explosion draw transitions. '
                'The code-only PR head passed both CI workflows before this documentation consolidation; '
                'check CI for the current head separately. The next research step is the unguarded '
                'deletion lookup of nonpolygon targets, target identity/lifetime and stage ordering. '
                'No complete write gate or original-game test is claimed.\n\n'
                'Recent increments: [#155](#pr-155) · [#156](#pr-156) · '
                '[#157](#pr-157) · [#158](#pr-158). The earlier paragraphs below '
                'are retained as the historical progression.\n\n'
                'The documentation consolidation is reproducible with [the migration/check tool](../modern/tools/consolidate_d1_journal.py). Run it normally to check the consolidated layout, or use `--root /path/to/pre-consolidation-checkout --apply` on the previous PR #158 head to replay the one-time migration. No game data is required.\n\n')
            assert text.count('## Current work\n\n') == 1
            text = text.replace('## Current work\n\n', '## Current work\n\n'+checkpoint, 1)
            text = text.replace('After publication, resume original DOS normal storage profile research\n'
                                'as described below, followed by bounded C89 side construction and\n'
                                'actual object/AI path-point containment.',
                                'At the publication checkpoint, the next steps were original DOS normal storage profile research,\n'
                                'bounded C89 side construction and actual object/AI path-point containment.\n'
                                'See the current checkpoint below for subsequent progress.', 1)
        else:
            marker = '## 1. About Descent – Ingenieurskunst von 1995\n'
            assert text.count(marker) == 1
            toc = ('**Aktuelle Forschungsabschnitte:**\n\n'
                   '- [PR #155 – Textur-Override und Teilmodellmaske](#pr-155)\n'
                   '- [PR #156 – Inneres Waffenmodell](#pr-156)\n'
                   '- [PR #157 – Modellwechsel bei Explosion und Zerstörung](#pr-157)\n'
                   '- [PR #158 – Teilmodellmaske nach dem Explosionspfad](#pr-158)\n\n')
            text = text.replace(marker, toc+marker, 1)
        changed[canonical] = relink(text.rstrip()+'\n\n'+'\n'.join(parts))
    for path in root.rglob('*.md'):
        rel = path.relative_to(root).as_posix()
        if rel in SUPPLEMENTS or rel in changed or '.git' in path.parts:
            continue
        content = path.read_text(encoding='utf-8')
        fixed = relink(content)
        if content != fixed:
            changed[rel] = fixed
    return changed


def local_links_ok(root, changes):
    # Validate the migrated cross-references rather than other historical
    # Markdown links that are outside this maintenance increment.
    for rel,content in changes.items():
        assert not OLD_LINK.search(content), rel
        for m in re.finditer(r'\]\(([^)\s]*?(?:project-handoff\.md|DESCENT_TECHNIK_UND_MATHEMATIK\.md))#pr-(15[5-8])\)',content):
            destination = (root/rel).parent/m[1]
            key = destination.resolve().relative_to(root.resolve()).as_posix()
            target = changes.get(key)
            assert target is not None or destination.is_file(), (rel,key)
            if target is None:
                target = destination.read_text(encoding='utf-8')
            assert f'<a name="pr-{m[2]}"></a>' in target, (rel,key,m[2])


def check(root):
    docs = {}
    for canonical in (HANDOFF,JOURNAL):
        text = (root/canonical).read_text(encoding='utf-8')
        for i in NUMBERS:
            assert text.count(f'<a name="pr-{i}"></a>') == 1, (canonical,i)
        docs[canonical] = text
    assert all(not (root/path).exists() for path in SUPPLEMENTS)
    for path in root.rglob('*.md'):
        if '.git' in path.parts:
            continue
        docs[path.relative_to(root).as_posix()] = path.read_text(encoding='utf-8')
    local_links_ok(root,docs)
    print(f'Checked {len(docs)} Markdown files; eight unique anchors, no old supplement links.')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--root',type=Path,default=Path('.'))
    parser.add_argument('--apply',action='store_true')
    args = parser.parse_args()
    root = args.root.resolve()
    if args.apply:
        assert all((root/path).is_file() for path in SUPPLEMENTS)
        changed = assemble(root)
        local_links_ok(root,changed)
        for rel,text in changed.items():
            (root/rel).write_text(text,encoding='utf-8')
        for rel in SUPPLEMENTS:
            (root/rel).unlink()
        print(f'Updated {len(changed)} Markdown files; removed {len(SUPPLEMENTS)} supplements.')
    check(root)


if __name__ == '__main__':
    main()
