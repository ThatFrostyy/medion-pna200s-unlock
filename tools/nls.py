#!/usr/bin/env python3
"""Adds Slavic regional settings and code pages to the ROM's wince.nls.
make(data) returns the new file. Nothing of the original file is in this script."""
import struct
W = lambda s: s.split()
NB = "\u00a0"
C = "\uffff"
# lcid, english, abbr, native, country, ctry abbr, native country, phone, currency, symbol, thousands, codepages,
# leading zero in time, first week rule, short dates, long dates, year-month, times, AM/PM, days, short days, months, short months, calendar
L = [
 (0x081A, "Serbian", "SRL", "srpski", "Serbia", "SRB", "Srbija", 381, "RSD", "RSD", ".", (852, 1250), 1, 0,
  ["d.M.yyyy.", "dd.MM.yyyy.", "d.M.yy.", "dd.MM.yy.", "yyyy-MM-dd"], ["dddd, d. MMMM yyyy.", "d. MMMM yyyy.", "d. MMM yyyy."], ["MMMM yyyy."],
  ["HH:mm:ss", "H:mm:ss", "HH:mm", "H:mm"], ("", ""),
  W("ponedeljak utorak sreda četvrtak petak subota nedelja"), W("pon uto sre čet pet sub ned"),
  W("januar februar mart april maj jun jul avgust septembar oktobar novembar decembar"), W("jan feb mar apr maj jun jul avg sep okt nov dec"), "Gregorijanski kalendar"),
 (0x041A, "Croatian", "HRV", "hrvatski", "Croatia", "HRV", "Hrvatska", 385, "EUR", "€", ".", (852, 1250), 1, 0,
  ["d.M.yyyy.", "dd.MM.yyyy.", "d.M.yy.", "dd.MM.yy.", "yyyy-MM-dd"], ["dddd, d. MMMM yyyy.", "d. MMMM yyyy.", "d. MMM yyyy."], ["MMMM yyyy."],
  ["HH:mm:ss", "H:mm:ss", "HH:mm", "H:mm"], ("", ""),
  W("ponedjeljak utorak srijeda četvrtak petak subota nedjelja"), W("pon uto sri čet pet sub ned"),
  W("siječanj veljača ožujak travanj svibanj lipanj srpanj kolovoz rujan listopad studeni prosinac"), W("sij vlj ožu tra svi lip srp kol ruj lis stu pro"), "Gregorijanski kalendar"),
 (0x0424, "Slovenian", "SLV", "slovenski", "Slovenia", "SVN", "Slovenija", 386, "EUR", "€", ".", (852, 1250), 0, 0,
  ["d. M. yyyy", "dd. MM. yyyy", "d.M.yyyy", "d. M. yy", "yyyy-MM-dd"], ["dddd, d. MMMM yyyy", "d. MMMM yyyy", "d. MMM yyyy"], ["MMMM yyyy"],
  ["H:mm:ss", "HH:mm:ss", "H:mm", "HH:mm"], ("", ""),
  W("ponedeljek torek sreda četrtek petek sobota nedelja"), W("pon tor sre čet pet sob ned"),
  W("januar februar marec april maj junij julij avgust september oktober november december"), W("jan feb mar apr maj jun jul avg sep okt nov dec"), "Gregorijanski koledar"),
 (0x041B, "Slovak", "SKY", "slovenčina", "Slovakia", "SVK", "Slovenská republika", 421, "EUR", "€", NB, (852, 1250), 0, 2,
  ["d. M. yyyy", "dd. MM. yyyy", "d.M.yyyy", "d. M. yy", "yyyy-MM-dd"], ["dddd, d. MMMM yyyy", "d. MMMM yyyy", "d. MMM yyyy"], ["MMMM yyyy"],
  ["H:mm:ss", "HH:mm:ss", "H:mm", "HH:mm"], ("", ""),
  W("pondelok utorok streda štvrtok piatok sobota nedeľa"), W("po ut st št pi so ne"),
  W("január február marec apríl máj jún júl august september október november december"), W("jan feb mar apr máj jún júl aug sep okt nov dec"), "Gregoriánsky kalendár"),
 (0x0405, "Czech", "CSY", "čeština", "Czech Republic", "CZE", "Česká republika", 420, "CZK", "Kč", NB, (852, 1250), 0, 2,
  ["d.M.yyyy", "dd.MM.yyyy", "d. M. yyyy", "d.M.yy", "yyyy-MM-dd"], ["dddd d. MMMM yyyy", "d. MMMM yyyy", "d. MMM yyyy"], ["MMMM yyyy"],
  ["H:mm:ss", "HH:mm:ss", "H:mm", "HH:mm"], ("dop.", "odp."),
  W("pondělí úterý středa čtvrtek pátek sobota neděle"), W("po út st čt pá so ne"),
  W("leden únor březen duben květen červen červenec srpen září říjen listopad prosinec"), W("led úno bře dub kvě čvn čvc srp zář říj lis pro"), "Gregoriánský kalendář"),
 (0x0415, "Polish", "PLK", "polski", "Poland", "POL", "Polska", 48, "PLN", "zł", NB, (852, 1250), 1, 2,
  ["dd.MM.yyyy", "d.MM.yyyy", "dd.MM.yy", "yyyy-MM-dd"], ["dddd, d MMMM yyyy", "d MMMM yyyy", "d MMM yyyy"], ["MMMM yyyy"],
  ["HH:mm:ss", "H:mm:ss", "HH:mm", "H:mm"], ("", ""),
  W("poniedziałek wtorek środa czwartek piątek sobota niedziela"), W("pon wt śr czw pt sob niedz"),
  W("styczeń luty marzec kwiecień maj czerwiec lipiec sierpień wrzesień październik listopad grudzień"), W("sty lut mar kwi maj cze lip sie wrz paź lis gru"), "Kalendarz gregoriański"),
 (0x0419, "Russian", "RUS", "русский", "Russia", "RUS", "Россия", 7, "RUB", "руб.", NB, (866, 1251), 0, 0,
  ["dd.MM.yyyy", "dd.MM.yy", "d.M.yy", "yyyy-MM-dd"], ["d MMMM yyyy 'г.'", "dddd, d MMMM yyyy 'г.'", "dd MMMM yyyy 'г.'"], ["MMMM yyyy 'г.'"],
  ["H:mm:ss", "HH:mm:ss", "H:mm", "HH:mm"], ("", ""),
  W("понедельник вторник среда четверг пятница суббота воскресенье"), W("Пн Вт Ср Чт Пт Сб Вс"),
  W("Январь Февраль Март Апрель Май Июнь Июль Август Сентябрь Октябрь Ноябрь Декабрь"), W("янв фев мар апр май июн июл авг сен окт ноя дек"), "Григорианский календарь"),
 (0x0422, "Ukrainian", "UKR", "українська", "Ukraine", "UKR", "Україна", 380, "UAH", "грн.", NB, (866, 1251), 0, 0,
  ["dd.MM.yyyy", "dd.MM.yy", "d.M.yy", "yyyy-MM-dd"], ["d MMMM yyyy 'р.'", "dddd, d MMMM yyyy 'р.'", "dd MMMM yyyy 'р.'"], ["MMMM yyyy 'р.'"],
  ["H:mm:ss", "HH:mm:ss", "H:mm", "HH:mm"], ("", ""),
  W("понеділок вівторок середа четвер п'ятниця субота неділя"), W("Пн Вт Ср Чт Пт Сб Нд"),
  W("Січень Лютий Березень Квітень Травень Червень Липень Серпень Вересень Жовтень Листопад Грудень"), W("Січ Лют Бер Кві Тра Чер Лип Сер Вер Жов Лис Гру"), "Григоріанський календар"),
 (0x0402, "Bulgarian", "BGR", "български", "Bulgaria", "BGR", "България", 359, "EUR", "€", NB, (866, 1251), 0, 2,
  ["d.M.yyyy 'г.'", "dd.MM.yyyy 'г.'", "d.M.yyyy", "dd.MM.yy", "yyyy-MM-dd"], ["dddd, d MMMM yyyy 'г.'", "d MMMM yyyy 'г.'"], ["MMMM yyyy 'г.'"],
  ["H:mm:ss", "HH:mm:ss", "H:mm", "HH:mm"], ("", ""),
  W("понеделник вторник сряда четвъртък петък събота неделя"), W("пн вт ср чт пт сб нд"),
  W("януари февруари март април май юни юли август септември октомври ноември декември"), W("яну фев мар апр май юни юли авг сеп окт ное дек"), "Григориански календар"),
 (0x042F, "Macedonian", "MKI", "македонски", "Macedonia", "MKD", "Македонија", 389, "MKD", "ден.", ".", (866, 1251), 1, 0,
  ["dd.MM.yyyy", "d.M.yyyy", "dd.MM.yy", "yyyy-MM-dd"], ["dddd, dd MMMM yyyy", "d MMMM yyyy"], ["MMMM yyyy"],
  ["HH:mm:ss", "H:mm:ss", "HH:mm", "H:mm"], ("", ""),
  W("понеделник вторник среда четврток петок сабота недела"), W("пон втр срд чет пет саб нед"),
  W("јануари февруари март април мај јуни јули август септември октомври ноември декември"), W("јан фев мар апр мај јун јул авг сеп окт ное дек"), "Грегоријански календар"),
]


def record(e):
    (lcid, en, ab, nat, ctry, cab, nctry, phone, cur, sym, tho, cps, tlz, wk, sd, ld, ym, tm, ap, days, sdays, mon, smon, cal) = e
    assert len(days) == len(sdays) == 7 and len(mon) == len(smon) == 12
    lst = lambda x: "".join(i + "\0" for i in x) + "\0"
    f = [en, en, ab, nat, ctry, ctry, cab, nctry, ";", ",", tho, sym, ",", tho, "3;0", "3;0", ".", ":"]
    f = [x + "\0" for x in f] + [lst(sd), lst(ld), lst(ym), lst(tm), "0" + C + "\0" + "1" + C + cal + "\0\0", ap[0] + "\0", ap[1] + "\0"]
    f += [x + "\0" for x in days + sdays + mon + [""] + smon + ["", ""]] + ["-\0"]
    assert len(f) == 67
    hdr = bytes([0, 2, 1, 1, 2, 2, 3, 8, 1, 1, 0, tlz, 1, 0, wk, 9])
    t, o = [], 0
    f = [x.encode("utf-16le") for x in f]
    for x in f[:-1]:
        o += len(x)
        t.append(o)
    b = hdr + struct.pack("<3H", lcid, lcid, 0) + struct.pack("<66H", *t) + "0123456789\0".encode("utf-16le")
    b += (cur + "\0").encode("utf-16le") + struct.pack("<4I", phone, phone, *cps) + b"".join(f)
    return b + bytes(-len(b) % 4)


def codepage(cp, like):
    """Single byte code page in the same layout as the ROM's 1252 table."""
    m = []
    for i in range(256):
        try:
            m.append(ord(bytes([i]).decode("cp%d" % cp)))
        except UnicodeDecodeError:
            m.append(i)
    rev = sorted((u, i) for i, u in enumerate(m))
    rng, data = [], bytearray()
    for u, i in rev:
        if rng and rng[-1][1] == u - 1:
            rng[-1][1] = u
        else:
            rng.append([u, u, len(data)])
        data.append(i)
    base = 0x200 + 8 * len(rng)
    h = bytearray(like[:0x40])
    struct.pack_into("<I", h, 56, len(rng))
    b = bytes(h) + struct.pack("<256H", *m) + b"".join(struct.pack("<4H", a, z, base + p, 0) for a, z, p in rng) + bytes(data)
    return b + bytes(-len(b) % 4)


def make(d):
    n, nc, ncp, a, b = struct.unpack_from("<5I", d)
    pairs = lambda o, k: [struct.unpack_from("<II", d, o + 8 * i) for i in range(k)]
    loc, cal, cps = pairs(20, n), pairs(20 + 8 * n, nc), pairs(20 + 8 * (n + nc), ncp)
    old_end = 20 + 8 * (n + nc + ncp)
    new_cp = [852, 866, 1250, 1251]
    grow = 8 * (len(L) + len(new_cp))
    tail = d[old_end:]
    tail += bytes(-(len(tail) + old_end + grow) % 4)
    like = d[dict(cps)[1252]:]
    pos = old_end + grow + len(tail)
    extra = b""
    for e in L:
        r = record(e)
        loc.append((e[0], pos + len(extra) - grow))
        extra += r
    for c in new_cp:
        r = codepage(c, like)
        cps.append((c, pos + len(extra) - grow))
        extra += r
    out = struct.pack("<5I", len(loc), nc, len(cps), a + grow, b + grow)
    for t in (sorted(loc), cal, sorted(cps)):
        out += b"".join(struct.pack("<II", k, o + grow) for k, o in t)
    assert len(out) == old_end + grow
    return out + tail + extra
