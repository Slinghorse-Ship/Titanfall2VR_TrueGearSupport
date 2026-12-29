"""Summarize a local TrueGear trace without starting the addon or touching the Player."""
import argparse
from collections import Counter
import os
from pathlib import Path


def summarize(lines):
    sent, dropped, observed, probes, unmapped, controls = [Counter() for _ in range(6)]
    waiting = sending = 0
    total = 62
    samples = []
    hints = []
    for line in lines:
        bits = line.split()
        if len(bits)<2 or not bits[0].isdigit():
            continue
        row = bits[1:]
        if row[0]=='TrueGear' and len(row)>1 and row[1] in ('0.2.0','0.2.1','0.2.2','0.2.3'):
            total = 61
        if row[:2] == ['Shake','sent'] and len(row)>2:
            sent[row[2]] += 1
            if row[2].startswith('controller_'):
                samples.append((int(bits[0]),row[2]))
            for field in row[3:]:
                k, _, v = field.partition('=')
                if v.isdigit() and k=='queued_ms':
                    waiting=max(waiting,int(v))
                if v.isdigit() and k=='send_ms':
                    sending=max(sending,int(v))
        elif row[0]=='event' and len(row)>1:
            observed[row[1]]+=1
        elif row[0]=='drop':
            dropped[' '.join(row[1:3])]+=1
        elif row[0]=='probe' and len(row)>2:
            probe=' '.join(row[2:4]) if row[2]=='slide' else row[2]
            probes[probe]+=1
            if row[2] in ('ability','projectile_end','counter','displacement','damage','enemy_step','slide'):
                hints.append((int(bits[0]),' '.join(row[2:4])))
            if row[2]=='ability' and len(row)>=5 and row[4]=='mapped=':
                unmapped[row[3]]+=1
        elif row[0]=='xr' and len(row)>1:
            controls[row[1]]+=1
        elif row[0] in ('xr_bound','vm_bind_failed','trace_overflow','disconnect','stop'):
            probes[' '.join(row[:2])]+=1
    print(f'Spielereignisse {sum(observed.values())}, unterschiedliche Muster {len(observed)} von {total}')
    print(f'Gesendet {sum(sent.values())} inkl. Controller, maximale Wartezeit {waiting} ms, Sendezeit {sending} ms')
    for label, counter in [('Eingang',observed),('Quest',controls),('Gesendet',sent),
                           ('Verworfen',dropped),('Diagnose',probes),('Ohne eigenes Muster',unmapped)]:
        print(label)
        for key,n in counter.most_common():
            print(f'  {n:6}  {key}')
    if samples:
        print('Letzte Controller-Muster mit zeitnahen Hinweisen (±200 ms, kein Ursachennachweis)')
        for stamp,key in samples[-12:]:
            nearby = sorted({hint for at,hint in hints if abs(stamp-at)<=200})
            print(f'  {stamp/1000:8.3f} s  {key}  {", ".join(nearby) or "ohne Hinweis"}')
    print('Gesendet bestätigt die lokale Übertragung. Die Weste liefert hier keine Rückmeldung.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    default = Path(os.getenv('LOCALAPPDATA','.')) / 'TF2VR-TrueGear/Logs/session.log'
    parser.add_argument('path',nargs='?',type=Path,default=default)
    path=parser.parse_args().path
    if not path.is_file():
        parser.error(f'Kein Protokoll unter {path}')
    with path.open(encoding='utf-8',errors='replace') as trace:
        summarize(trace)
