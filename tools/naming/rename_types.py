#!/usr/bin/env python3
"""rename_types.py -- give every C++ class, struct and enum of the project its name by docs/project/12_CPP_NAMING.md §2b.

    python tools/naming/rename_types.py plan  [--jobs 8] [--only <path part>]   (Build/naming/types_plan.json + types_report.txt)
    python tools/naming/rename_types.py apply                                     (applies Build/naming/types_plan.json)

The rule (the owner, 2026-12-05): a class is c<Name> (class CueTrack -> cCueTrack), a struct s<Name> (struct CueTiming ->
sCueTiming), an enum or enum class e<Name> (enum class Key -> eKey). The keyword of the type's definition decides
(a class template too). Type aliases (using / typedef), unions and template parameters keep their names.

Like rename_cpp.py (whose setup it shares: the compile databases, libclang, the third-party folders it never edits), the
C++ is read with libclang. Each type defined in the project's own files is found by its clang USR, with every token that
names it: its declarations (forward ones too), the references to it (Foo x, Foo::, Foo<T>, a base class, a template
argument) and its constructors' and destructor's names. A type only declared by the project (a third-party struct
forward-declared, struct SDL_Window;) keeps its name. `plan` is also the checker: its report lists every type whose name
does not follow the rule ("renamed: 0" when all do).
"""
import argparse
import json
import multiprocessing
import os
import re
import sys
import time
from collections import defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import rename_cpp as rc   # noqa: E402  (the shared setup)

ROOT = rc.ROOT
OUT = rc.OUT


def collect(job):
    import clang.cindex as ci
    if not ci.Config.loaded and job[0] != 'android' and rc.libclang_path():
        ci.Config.set_library_file(rc.libclang_path())
    config, entry = job
    src, args = rc.tu_args(config, entry)
    index = ci.Index.create()
    try:
        tu = index.parse(src, args=args, options=ci.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD)
    except ci.TranslationUnitLoadError as e:
        return {'src': src, 'error': str(e)}
    files, texts = {}, {}

    import ctypes
    sl = ci.conf.lib.clang_getSpellingLocation
    sl.argtypes = [ci.SourceLocation, ctypes.POINTER(ci.c_object_p), ctypes.POINTER(ctypes.c_uint),
                   ctypes.POINTER(ctypes.c_uint), ctypes.POINTER(ctypes.c_uint)]
    sl.restype = None

    def where(loc):
        # the spelling location: a token inside a macro argument is where it is written
        if loc.file is None:
            return None, 0
        fp, a, b, off = ci.c_object_p(), ctypes.c_uint(), ctypes.c_uint(), ctypes.c_uint()
        sl(loc, ctypes.byref(fp), ctypes.byref(a), ctypes.byref(b), ctypes.byref(off))
        if not fp:
            return None, 0
        name = ci.File(fp).name
        r = files.get(name)
        if r is None:
            r = files[name] = (rc.rel(name) if rc.is_project(name) else '')
        return r, off.value

    def text(r):
        t = texts.get(r)
        if t is None:
            t = texts[r] = (ROOT / r).read_bytes()
        return t

    ident = re.compile(rb'[A-Za-z0-9_]')

    def token_ok(r, off, name):
        t = text(r)
        b = name.encode()
        if t[off:off + len(b)] != b:
            return False
        before = t[off - 1:off] if off > 0 else b' '
        after = t[off + len(b):off + len(b) + 1]
        return not ident.match(before) and not ident.match(after or b' ')

    def find_name_from(r, off, name, span=80):
        """The name's token at or after off (a destructor's ~ Foo, a struct keyword before its name)."""
        t = text(r)
        b = name.encode()
        for m in re.finditer(rb'(?<![A-Za-z0-9_])' + re.escape(b) + rb'(?![A-Za-z0-9_])', t[off:off + span]):
            return off + m.start()
        return None

    K = ci.CursorKind
    TYPE_DECLS = {K.CLASS_DECL: 'class', K.STRUCT_DECL: 'struct', K.ENUM_DECL: 'enum', K.CLASS_TEMPLATE: 'template',
                  K.CLASS_TEMPLATE_PARTIAL_SPECIALIZATION: 'partial'}
    types, refs = {}, defaultdict(set)

    def keyword_of(cur):
        """class or struct: the keyword written before a class template's name."""
        r, off = where(cur.location)
        if not r:
            return None
        head = text(r)[max(0, off - 200):off]
        m = re.findall(rb'\b(class|struct|union)\s+(?:alignas\s*\([^)]*\)\s*)?(?:\w+::)*$', head)
        return m[-1].decode() if m else None

    stack = [tu.cursor]
    while stack:
        cur = stack.pop()
        for ch in cur.get_children():
            loc = ch.location
            fname = loc.file.name if loc.file else None
            if not fname:
                stack.append(ch)
                continue
            if cur.kind in (K.TRANSLATION_UNIT, K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL) and not rc.is_project(fname) \
                    and ch.kind not in (K.NAMESPACE, K.LINKAGE_SPEC, K.UNEXPOSED_DECL):
                continue   # a third-party header's declarations
            kind = TYPE_DECLS.get(ch.kind)
            anon = hasattr(ch, 'is_anonymous') and ch.is_anonymous()
            if kind and ch.spelling and not anon:
                r, off = where(loc)
                name = ch.spelling
                if r and name and '(' not in name and token_ok(r, off, name):
                    if kind == 'partial':   # Foo<T*>: the template's name (its own USR is the specialization's)
                        tmpl = ch.referenced if ch.referenced is not None else None
                        for c2 in ch.get_children():
                            if c2.kind == K.TEMPLATE_REF and c2.referenced is not None:
                                tmpl = c2.referenced
                                break
                        if tmpl is not None and tmpl.get_usr():
                            refs[tmpl.get_usr()].add((r, off))
                    else:
                        usr = ch.get_usr()
                        if usr:
                            d = types.setdefault(usr, {'name': name, 'kind': None, 'defined': False, 'at': set(),
                                                       'parent': (ch.semantic_parent.get_usr() or '') if ch.semantic_parent else ''})
                            d['at'].add((r, off))
                            if ch.is_definition():
                                d['defined'] = True
                                if kind == 'template':
                                    d['kind'] = keyword_of(ch) or 'class'
                                elif kind == 'class':
                                    # libclang: CLASS_DECL for "class"; STRUCT_DECL for "struct"; a union is UNION_DECL (not here)
                                    d['kind'] = 'class'
                                else:
                                    d['kind'] = kind
                            elif d['kind'] is None and kind == 'enum':
                                d['kind'] = 'enum'
            elif ch.kind in (K.CONSTRUCTOR, K.DESTRUCTOR):
                parent = ch.semantic_parent
                if parent is not None and parent.get_usr():
                    r, off = where(loc)
                    pname = parent.spelling
                    if r and pname:
                        at = off if ch.kind == K.CONSTRUCTOR else find_name_from(r, off, pname, 12)
                        if at is not None and token_ok(r, at, pname):
                            refs[parent.get_usr()].add((r, at))
            elif ch.kind in (K.TYPE_REF, K.TEMPLATE_REF):
                target = ch.referenced
                if target is not None and target.get_usr():
                    tname = target.spelling
                    r, off = where(loc)
                    if r and tname:
                        # a TYPE_REF's spelling can be "struct Foo" or "ns::Foo": its location is the name's (or the keyword's)
                        at = off if token_ok(r, off, tname) else find_name_from(r, off, tname, 40)
                        if at is not None and token_ok(r, at, tname):
                            refs[target.get_usr()].add((r, at))
            stack.append(ch)
    return {'src': src, 'config': config,
            'types': {u: dict(d, at=sorted(d['at'])) for u, d in types.items()},
            'refs': {u: sorted(v) for u, v in refs.items()},
            'diag': [str(d) for d in tu.diagnostics if d.severity >= 3][:5]}


PREFIX = {'class': 'c', 'struct': 's', 'enum': 'e'}


def new_name(name, kind):
    p = PREFIX[kind]
    if re.match(p + r'[A-Z0-9]', name):
        return name   # already follows the rule
    body = name[0].upper() + name[1:]
    return p + body


def plan(a):
    OUT.mkdir(parents=True, exist_ok=True)
    jobs = rc.jobs_for(a.only)
    print(f'{len(jobs)} translation units', flush=True)
    t0 = time.time()
    results = []
    for group in ([j for j in jobs if j[0] != 'android'], [j for j in jobs if j[0] == 'android']):
        if not group:
            continue
        with multiprocessing.Pool(a.jobs) as pool:
            for res in pool.imap_unordered(collect, group, chunksize=1):
                results.append(res)
                if len(results) % 40 == 0:
                    print(f'  {len(results)}/{len(jobs)} ({time.time() - t0:.0f} s)', flush=True)
    types, refs, errors, seen = {}, defaultdict(set), [], set()
    for res in results:
        if 'error' in res:
            errors.append(f"{res['src']}: {res['error']}")
            continue
        if res['diag']:
            errors.append(f"{res['config']} {res['src']}: " + ' | '.join(res['diag'][:2]))
        for usr, d in res['types'].items():
            cur = types.get(usr)
            at = set(map(tuple, d['at']))
            if cur is None:
                types[usr] = dict(d, at=at)
            else:
                cur['at'] |= at
                cur['defined'] = cur['defined'] or d['defined']
                if d['kind'] and (cur['kind'] is None or d['defined']):
                    cur['kind'] = d['kind']
            for r, _ in at:
                seen.add(r)
        for usr, v in res['refs'].items():
            refs[usr] |= set(map(tuple, v))
    rename, kept = {}, defaultdict(list)
    for usr, d in types.items():
        if not d['defined']:
            kept['only declared by the project (defined by third-party code or nowhere)'].append(d['name'])
            continue
        if d['kind'] not in PREFIX:
            kept['a union'].append(d['name'])
            continue
        n = new_name(d['name'], d['kind'])
        if n != d['name']:
            rename[usr] = n
    # two types becoming one name in one scope, or a new name already taken there
    by_scope = defaultdict(lambda: defaultdict(set))
    names_in_scope = defaultdict(set)
    for usr, d in types.items():
        names_in_scope[d['parent']].add(d['name'])
    collisions = []
    for usr, n in rename.items():
        by_scope[types[usr]['parent']][n].add(types[usr]['name'])
    for p, m in by_scope.items():
        for n, olds in m.items():
            if len(olds) > 1 or n in names_in_scope[p]:
                collisions.append((p, n, sorted(olds)))
    bad = {(p, n) for p, n, _ in collisions}
    for usr in [u for u, n in rename.items() if (types[u]['parent'], n) in bad]:
        kept['the new name would collide (see the report)'].append(types[usr]['name'])
        del rename[usr]
    edits, clash = {}, []
    for usr, n in rename.items():
        old = types[usr]['name']
        for key in types[usr]['at'] | refs.get(usr, set()):
            if key in edits and edits[key][1] != n:
                clash.append((key, old, edits[key][1], n))
                continue
            edits[key] = (old, n)
    project_files = sorted(r for r in (rc.rel(p) for p in ROOT.rglob('*') if p.suffix in rc.CPP_EXT)
                           if r and not r.startswith(rc.EXCLUDE) and not r.startswith(('tools/naming', 'build/')))
    touched = {r for r, _ in edits} | seen
    unseen = [r for r in project_files if r not in touched]
    plan_data = {'edits': [[r, off, o, n] for (r, off), (o, n) in sorted(edits.items())],
                 'map': {types[u]['name']: n for u, n in rename.items()}}
    (OUT / 'types_plan.json').write_text(json.dumps(plan_data, ensure_ascii=False), encoding='utf-8')
    by_kind = defaultdict(int)
    for u in rename:
        by_kind[types[u]['kind']] += 1
    lines = [f'translation units: {len(jobs)}, parse problems: {len(errors)}',
             f'types: {len(types)}, renamed: {len(rename)} ({dict(by_kind)}), kept: {sum(len(v) for v in kept.values())}',
             f'edits: {len(edits)} in {len({r for r, _ in edits})} files', '']
    lines += ['== renamed'] + sorted(f'{types[u]["kind"]:6} {types[u]["name"]} -> {n}' for u, n in rename.items())
    lines += ['', '== kept, by reason'] + [f'{k}: {len(v)}: ' + ', '.join(sorted(set(v))[:120]) for k, v in kept.items()]
    lines += ['', f'== collisions ({len(collisions)})'] + [f'{n}: {o}  (in {p})' for p, n, o in collisions]
    lines += ['', f'== one token, two new names ({len(clash)})'] + [str(c) for c in clash[:200]]
    lines += ['', f'== project files no build parses ({len(unseen)})'] + unseen
    lines += ['', f'== parse problems ({len(errors)})'] + errors
    (OUT / 'types_report.txt').write_text('\n'.join(lines), encoding='utf-8')
    print('\n'.join(lines[:3]))
    print(f'{OUT / "types_report.txt"}  ({time.time() - t0:.0f} s)')


def apply(a):
    data = json.loads((OUT / 'types_plan.json').read_text(encoding='utf-8'))
    by_file = defaultdict(list)
    for r, off, old, new in data['edits']:
        by_file[r].append((off, old, new))
    bad = 0
    for r, items in sorted(by_file.items()):
        p = ROOT / r
        b = bytearray(p.read_bytes())
        for off, old, new in sorted(items, reverse=True):
            ob = old.encode()
            if bytes(b[off:off + len(ob)]) != ob:
                bad += 1
                print(f'  skipped {r}:{off}: expected {old}')
                continue
            b[off:off + len(ob)] = new.encode()
        p.write_bytes(bytes(b))
    print(f'applied {len(data["edits"]) - bad} edits in {len(by_file)} files ({bad} skipped)')


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('what', choices=['plan', 'apply'])
    ap.add_argument('--jobs', type=int, default=max(1, (os.cpu_count() or 4) - 2))
    ap.add_argument('--only', default='', help='only the translation units whose path contains this')
    a = ap.parse_args()
    plan(a) if a.what == 'plan' else apply(a)


if __name__ == '__main__':
    main()
