from pathlib import Path
import re, math, sys
if len(sys.argv) != 2: sys.exit('Usage: python3 tools/generate_dictionary.py PATH_TO_2018_LISTS')
out=Path(__file__).resolve().parent.parent/'data'
for lang,pattern in [('en','(?:[ai]|[a-z]{2,30})'),('ru','(?:[авикосуя]|[а-яё]{2,30})')]:
    seen=set(); rows=[]
    for line in (Path(sys.argv[1])/(lang+'_50k.txt')).read_text().splitlines():
        try: word,count=line.rsplit(' ',1); count=int(count)
        except ValueError: continue
        if word in seen or not re.fullmatch(pattern,word):continue
        seen.add(word); rows.append((word,count))

    low=math.log(rows[-1][1]);high=math.log(rows[0][1])
    # Scale word counts below the core word weights.
    with (out/(lang+'_words.inc')).open('w') as f:
        f.write('// FrequencyWords 2018, filtered and weighted; see data/README.md.\n')
        for word,count in rows:
            weight=round(20+50*(math.log(count)-low)/(high-low),2)
            f.write(f'{{"{word}", {weight:.2f}}},\n')
    print(lang,len(rows),rows[-1])
