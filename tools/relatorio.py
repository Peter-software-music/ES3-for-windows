"""Monta o relatorio de testes a partir dos arquivos gravados pelos proprios testes.

    python tools/relatorio.py --testes build/relatorios reports --pacote dist --versao 1.5.3 --saida dist

Entrada: arquivos JUnit (*.xml) e registros (*.log) das pastas indicadas. Linhas "MEDIDA nome = valor" dos
registros entram na tabela de medicoes. Saida: RELATORIO-DE-TESTES.html (para ler no navegador) e .md
(resumo da pagina do GitHub). Nenhum resultado e escrito a mao.
"""
import argparse
import datetime
import hashlib
import html
import os
import pathlib
import platform
import re
import sys
import xml.etree.ElementTree as ET

GRUPOS = {
    "motor": "Motor de áudio",
    "presets-de-fabrica": "Presets de fábrica",
    "plugin": "Plugin e programa independente, por dentro",
    "interface": "Interface operada com mouse simulado",
    "hospedeiro": "VST3 carregado por um hospedeiro de teste",
    "hospedeiro-instalado": "VST3 depois de instalado, no hospedeiro de teste",
    "pluginval": "pluginval, nível de rigor 10",
    "instalador": "Instalador, programa independente e remoção",
}


def ler_junit(arquivo):
    casos, verificacoes = [], 0
    for suite in ET.parse(arquivo).getroot().iter("testsuite"):
        verificacoes += int(suite.get("tests") or 0)
        for c in suite.iter("testcase"):
            problema = c.find("failure") if c.find("failure") is not None else c.find("error")
            texto = None if problema is None else ((problema.get("message") or "") + "\n" + (problema.text or "")).strip()
            casos.append({"nome": c.get("name"), "segundos": float(c.get("time") or 0), "falha": texto, "pulado": c.find("skipped") is not None})
    return casos, verificacoes


def ler_pluginval(arquivo):
    texto = arquivo.read_text(encoding="utf-8", errors="replace")
    nomes = list(dict.fromkeys(re.findall(r"^Completed tests in pluginval / (.+?)\s*$", texto, re.M)))
    aprovado = re.search(r"^SUCCESS\s*$", texto, re.M) is not None
    casos = [{"nome": n, "segundos": 0.0, "falha": None, "pulado": False} for n in nomes]
    if not aprovado:
        ruins = "\n".join(l for l in texto.splitlines() if "!!!" in l or "FAILED" in l)[:2000]
        casos.append({"nome": "Resultado final", "segundos": 0.0, "falha": ruins or "o pluginval nao terminou com SUCCESS", "pulado": False})
    return casos, len(casos)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("--testes", nargs="+", type=pathlib.Path, required=True)
    p.add_argument("--pacote", type=pathlib.Path)
    p.add_argument("--versao", required=True)
    p.add_argument("--saida", type=pathlib.Path, required=True)
    p.add_argument("--sistema", default=platform.platform())
    p.add_argument("--compilador", default="")
    a = p.parse_args()

    grupos, medidas = {}, []
    for pasta in a.testes:
        for f in sorted(pasta.glob("*.xml")):
            grupos[f.stem] = ler_junit(f)
        for f in sorted(pasta.glob("*.log")):
            texto = f.read_text(encoding="utf-8", errors="replace")
            medidas += [(f.stem, *m) for m in re.findall(r"MEDIDA (.+?) = (.+?)\s*$", texto, re.M)]
            if f.stem == "pluginval":
                grupos["pluginval"] = ler_pluginval(f)
    medidas = list(dict.fromkeys((n, v) for _, n, v in medidas))
    ordem = [g for g in GRUPOS if g in grupos] + [g for g in grupos if g not in GRUPOS]
    casos = [c for g in ordem for c in grupos[g][0]]
    falhas = [c for c in casos if c["falha"]]
    verificacoes = sum(grupos[g][1] for g in ordem)

    arquivos = []
    if a.pacote:
        for f in sorted(x for x in a.pacote.iterdir() if x.is_file() and not x.name.startswith("RELATORIO")):
            arquivos.append((f.name, f.stat().st_size, hashlib.sha256(f.read_bytes()).hexdigest()))

    env = os.environ.get
    execucao = f"{env('GITHUB_SERVER_URL')}/{env('GITHUB_REPOSITORY')}/actions/runs/{env('GITHUB_RUN_ID')}" if env("GITHUB_RUN_ID") else ""
    dados = [("Versão", a.versao), ("Data", datetime.datetime.now(datetime.timezone.utc).strftime("%d/%m/%Y %H:%M (UTC)")), ("Sistema", a.sistema)]
    if a.compilador:
        dados.append(("Compilador", a.compilador))
    if env("GITHUB_SHA"):
        dados.append(("Código testado", env("GITHUB_SHA")[:12]))
    if not casos:
        titulo = "Nenhum teste foi executado"
    elif falhas:
        titulo = f"{len(falhas)} de {len(casos)} testes falharam"
    else:
        titulo = f"Todos os {len(casos)} testes passaram"
    milhar = lambda n: f"{n:,}".replace(",", ".")
    limites = ("Este relatório cobre só o que as máquinas conseguem verificar. O uso dentro do FL Studio é testado à parte, "
               "por uma pessoa: o programa não está instalado no servidor de testes. A comparação de ouvido com um ES2 original também fica de fora.")

    # ---------------------------------------------------------------- Markdown
    md = [f"# ES3 — {titulo}", ""] + [f"- **{n}:** {v}" for n, v in dados] + [f"- **Verificações individuais:** {milhar(verificacoes)}", "", "| Grupo | Testes | Falhas |", "|---|---|---|"]
    for g in ordem:
        md.append(f"| {GRUPOS.get(g, g)} | {len(grupos[g][0])} | {sum(1 for c in grupos[g][0] if c['falha'])} |")
    if falhas:
        md += ["", "## Falhas", ""] + [f"- **{c['nome']}**: {c['falha'].splitlines()[0] if c['falha'] else ''}" for c in falhas]
    if medidas:
        md += ["", "## Medições", "", "| Medida | Valor |", "|---|---|"] + [f"| {n} | {v} |" for n, v in medidas]
    if arquivos:
        md += ["", "## Arquivos", "", "| Arquivo | Tamanho | SHA-256 |", "|---|---|---|"] + [f"| {n} | {milhar(t)} bytes | `{h}` |" for n, t, h in arquivos]
    md += ["", limites, "", "Gerado automaticamente por `tools/relatorio.py`."]

    # ---------------------------------------------------------------- HTML
    e = html.escape
    h = ["""<!DOCTYPE html><html lang="pt-BR"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>ES3: relatório de testes</title><style>
:root{color-scheme:light dark;--bg:#eef2f3;--fg:#14242b;--card:#fff;--line:#cbd6da;--soft:#5b6f77;--ok:#1c7a3d;--bad:#b3261e}
@media(prefers-color-scheme:dark){:root{--bg:#0c171b;--fg:#dfe9ec;--card:#13242a;--line:#2a434c;--soft:#93a9b1;--ok:#7fd694;--bad:#ff8a80}}
body{margin:0;background:var(--bg);color:var(--fg);font:16px/1.5 "Segoe UI",system-ui,sans-serif}main{max-width:940px;margin:0 auto;padding:32px 20px 60px}
h1{font-size:1.7rem;margin:0 0 4px}h2{font-size:1.15rem;margin:34px 0 8px}p{max-width:70ch}.ok{color:var(--ok)}.bad{color:var(--bad)}.soft{color:var(--soft)}
section,details{background:var(--card);border:1px solid var(--line);border-radius:6px;padding:12px 16px;margin:10px 0}summary{cursor:pointer;font-weight:600}
.rolar{overflow-x:auto}table{border-collapse:collapse;width:100%}td,th{text-align:left;padding:5px 12px 5px 0;border-bottom:1px solid var(--line);vertical-align:top}
tr:last-child td{border-bottom:0}td.n{text-align:right;font-variant-numeric:tabular-nums;white-space:nowrap}code{font-size:.82em;word-break:break-all}pre{white-space:pre-wrap;margin:4px 0}
</style></head><body><main>"""]
    h.append(f'<h1 class="{"bad" if falhas or not casos else "ok"}">{e(titulo)}</h1><p class="soft">{milhar(verificacoes)} verificações individuais. Gerado automaticamente a partir dos arquivos gravados pelos testes.</p>')
    h.append('<section class="rolar"><table>' + "".join(f"<tr><th>{e(n)}</th><td>{e(v)}</td></tr>" for n, v in dados)
             + (f'<tr><th>Registro completo</th><td><a href="{e(execucao)}">execução no GitHub</a></td></tr>' if execucao else "") + "</table></section>")
    h.append("<h2>Testes</h2>")
    for g in ordem:
        lista = grupos[g][0]
        ruins = sum(1 for c in lista if c["falha"])
        h.append(f'<details{" open" if ruins else ""}><summary>{e(GRUPOS.get(g, g))}: <span class="{"bad" if ruins else "ok"}">{f"{ruins} falha(s) em {len(lista)}" if ruins else f"{len(lista)} aprovados"}</span></summary><div class="rolar"><table>')
        for c in lista:
            estado = '<span class="bad">falhou</span>' if c["falha"] else ('<span class="soft">não se aplica</span>' if c["pulado"] else '<span class="ok">passou</span>')
            h.append(f'<tr><td>{e(c["nome"])}{"<pre>" + e(c["falha"]) + "</pre>" if c["falha"] else ""}</td><td>{estado}</td><td class="n">{(str(round(c["segundos"], 2)).replace(".", ",") + " s") if c["segundos"] else ""}</td></tr>')
        h.append("</table></div></details>")
    if medidas:
        h.append('<h2>Medições</h2><section class="rolar"><table>' + "".join(f"<tr><td>{e(n)}</td><td>{e(v)}</td></tr>" for n, v in medidas) + "</table></section>")
    if arquivos:
        h.append('<h2>Arquivos gerados</h2><section class="rolar"><table>' + "".join(f'<tr><td>{e(n)}<br><code class="soft">{k}</code></td><td class="n">{milhar(t)} bytes</td></tr>' for n, t, k in arquivos) + "</table></section>")
    h.append(f"<h2>O que este relatório não cobre</h2><p>{e(limites)}</p></main></body></html>")

    a.saida.mkdir(parents=True, exist_ok=True)
    (a.saida / "RELATORIO-DE-TESTES.html").write_text("\n".join(h), encoding="utf-8")
    (a.saida / "RELATORIO-DE-TESTES.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    print(titulo)
    return 1 if falhas or not casos else 0


if __name__ == "__main__":
    sys.exit(main())
