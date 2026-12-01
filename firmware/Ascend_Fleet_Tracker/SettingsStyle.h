#pragma once

static const char SETTINGS_STYLE[] PROGMEM=R"CSS(<style>
:root{color-scheme:dark;--bg:#0f1821;--surface:#182733;--line:#344757;--text:#f4f8fc;--subtle:#b9cad6;--blue:#a6d1ff;--action:#2166a6}
*{box-sizing:border-box}
body{margin:0 auto;padding:0 22px 48px;max-width:960px;background:var(--bg);color:var(--text);font:16px/1.5 system-ui,sans-serif}
header{padding:32px 0 18px}
h1{font-size:clamp(1.85rem,5vw,3.2rem);letter-spacing:-.045em;line-height:1.06;margin:0 0 10px}
h2{margin:0 0 12px;font-size:1.25rem}h3{margin:20px 0 6px;font-size:1rem}
p{margin:8px 0 14px}a{color:var(--blue);text-underline-offset:3px}
nav{display:flex;flex-wrap:wrap;gap:4px 10px;border-bottom:1px solid var(--line);margin-bottom:22px}
nav a{padding:9px 12px;min-height:44px;text-decoration:none;color:var(--subtle);border-radius:8px 8px 0 0}
nav a[aria-current=page]{background:var(--surface);color:var(--text);box-shadow:inset 0 -3px var(--blue)}
section{background:var(--surface);border:1px solid var(--line);padding:clamp(16px,3vw,25px);border-radius:14px;margin:16px 0;min-width:0}
article{background:var(--surface);border:1px solid var(--line);padding:12px 18px;margin:12px 0;border-radius:12px}
article svg{vertical-align:middle;background:var(--bg);border-radius:6px;margin-right:12px}
fieldset{border:0;border-top:1px solid var(--line);margin:18px 0;padding:14px 0 0;min-width:0}
legend{padding-right:12px;font-weight:650}
input,textarea,select,button{font:inherit;border:1px solid var(--line);border-radius:8px;color:var(--text)}
textarea,input[type=text],input[type=password],select{display:block;width:100%;background:var(--bg);padding:9px 11px;margin:4px 0 12px}
input[type=number]{max-width:100px;background:var(--bg);padding:6px 9px}
input[type=checkbox]{vertical-align:middle;width:1.05em;height:1.05em;margin:0 7px 0 0;accent-color:var(--blue)}
button,.action{display:inline-flex;align-items:center;min-height:44px;padding:7px 12px;margin:4px 4px 4px 0;background:var(--action);color:#fff;border:1px solid #5189c2;border-radius:8px;text-decoration:none;cursor:pointer}
label{display:block;margin:9px 0}
.muted,footer{color:var(--subtle)}
.notice{border-left:4px solid var(--blue);padding:10px 14px;background:var(--surface);border-radius:6px}
:focus-visible{outline:3px solid #9bd0ff;outline-offset:3px}
td,th{text-align:left;vertical-align:top;padding:8px;border-bottom:1px solid var(--line)}
table{width:100%;border-collapse:collapse}footer{margin-top:24px;font-size:.9rem}
@media(max-width:450px){body{padding-inline:14px}header{padding-top:24px}td,th{padding:6px}nav a{padding-inline:9px}}
</style>)CSS";
