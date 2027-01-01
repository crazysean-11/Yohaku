from pathlib import Path as P
import hashlib
s=P("rc3.lua").read_text()
assert hashlib.sha256(s.encode()).hexdigest()=="aa04a37f9253636a0bdf605e813f965f2dc743e02f3436d001f2fff39d386909"
s=s.replace('function request(card,grade,mask,daily,group)','function request(card,grade,mask,daily,group,kind,expected)').replace('pcall(receive,result,card,grade)','pcall(receive,result,card,grade,kind,expected)')

s=s[:s.index('-- Only after the RC2')]+P("plan.lua").read_text()+P("queue.lua").read_text()+s[s.index('local function page()'):]
s=s[:s.index('local function summary')]+P('home.lua').read_text()+s[s.index('pick=function(c,mask)'):]
s=s.replace('c.stats and "第 "..(c.groups+1).." 组"','c.stats and c[c.kind].label.." · 第 "..(c.groups+1).." 组"')
P('main.lua').write_text(s)
