import ctypes as c,sqlite3,time,subprocess,re
from pathlib import Path as P
lib=c.CDLL('/Applications/Parallels Desktop.app/Contents/Frameworks/liblua.1.dylib')
lib.luaL_newstate.restype=c.c_void_p
L=c.c_void_p(lib.luaL_newstate());lib.luaL_openlibs(L)
lib.lua_tolstring.restype=c.c_char_p
cb=c.CFUNCTYPE(c.c_int,c.c_void_p)
@cb
def scalar(l):
 l=c.c_void_p(l); sql=lib.lua_tolstring(l,1,None).decode()
 try:val=str(db.execute(sql).fetchone()[0])
 except Exception as e:print(e,sql);return 0
 lib.lua_pushstring(l,val.encode());return 1
lib.lua_pushcclosure(L,scalar,0);lib.lua_setglobal(L,b'scalar')
def run(code):
 if lib.luaL_loadstring(L,code.encode()) or lib.lua_pcallk(L,0,1,0,0,None):raise RuntimeError(lib.lua_tolstring(L,-1,None))
 res=lib.lua_tolstring(L,-1,None).decode();lib.lua_settop(L,0);return res
source=P('main.lua').read_text()
run('local floor,ceil,min,max=math.floor,math.ceil,math.min,math.max\nlocal bits={16,8,4,2,1,32,64,127}\n'+source[source.index('local function plan('):source.index('local function prepare(')]+'''
function calc(a)
 plan(a,scalar);cur=a
 local s=''
 for _,key in ipairs({'N','R','X'}) do
 local t=a[key];s=s..t.done..','..t.total..','..t.groups..','..t.goal..','..t.q..'|'
 end
 return s
end
function sqlfor(key)
 local x,y=queueSQL(cur,key);return x..'@'..y
end
return 'ok' ''')
p=P('lab');p.mkdir(exist_ok=True);(p/'study.id').write_text('YohakuStudy01\n')
file=p/'study.sqlite'
if file.exists():file.rename(p/('past'+str(time.time_ns())))
db=sqlite3.connect(file,isolation_level=None)
db.executescript('PRAGMA application_id=1497514801;PRAGMA user_version=2;PRAGMA synchronous=EXTRA;PRAGMA trusted_schema=OFF')
for sql in re.findall(r'db.q\("(CREATE [^"]+)"',P('project/schema.hpp').read_text()): db.execute(sql)
db.executemany("insert into word values(?1,16,'仮'||?1,'か','1','名词','测试','','','','')",[(i,) for i in range(6832)])
for k,v in re.findall(r'\{"(\w+)","([^"]*)"\}',P('project/schema.hpp').read_text()):db.execute('insert into k values(?,?)',(k,v))
day=int((time.time()+18000)//86400)
for i in range(35):db.execute('insert into s values(?,?,1,?,0,0,0)',(i,day-2,day))
def call(*args):
 global id,rev,stats
 out=subprocess.check_output(['./rc2mac',*args]).decode().split('\t')
 _,mask,rev,daily,group,id=out[:6]
 row=run('return calc({mask=%s,rev="%s",daily="%s",group="%s",%s})'%(mask,rev,daily,group,'done=true' if id=='DONE' else 'id="'+id+'"'))
 stats={k:([int(i) for i in t.split(',',4)[:4]],t.split(',',4)[4]) for k,t in zip('NRX',row.split('|'))}
def begin(key):
 global prev
 q=stats[key][1];assert q
 x,y=run('return sqlfor("'+key+'")').split('@')
 x+=re.search('exec\\(first\\.\\."([^"]+)"',source)[1]
 db.execute('begin immediate')
 assert db.execute(x).rowcount==1;db.execute('rollback')
 db.execute('begin immediate')
 assert db.execute(x).rowcount==1 and db.execute(y).rowcount==3;db.execute('commit')
 assert db.execute(x).rowcount==0
 call('open');assert id==q.split(',')[0] and stats[key][1]==q
def grade(g,key):
 call('grade',id,rev,str(g))
 if id!='DONE':
  q=db.execute("select val from k where key='queue'").fetchone()[0]
  assert q==stats[key][1],(key,q,stats)
call('open')
print('before',stats)
for j in range(2):
 begin('N')
 for i in range(10):grade(3 if i<5 else 1,'N')
 assert id=='DONE'
 call('open')
 print('reopen',stats)
 assert stats['N'][0]==[10*(j+1),20,j+1,2]
assert not stats['N'][1] and not stats['X'][1]
for j in range(4):
 begin('R')
 if j==0:grade(0,'R');grade(2,'R');call('open')
 while id!='DONE':grade(1,'R')
 assert stats['R'][0]==[min(35,10*(j+1)),35,j+1,4]
call('open');print('complete',stats)
assert not stats['N'][1] and not stats['R'][1]
begin('X')
for i in range(10):grade(3,'X')
call('open');print('extra',stats);assert stats['N'][0]==[20,20,2,2] and stats['X'][0][0]==10
call('counts','0','10',rev);assert not stats['N'][1] and not stats['X'][1]
print('OK')
# Different synthetic day with a short final group and no due reviews.
db.execute('delete from event');db.execute('delete from s')
call('counts','13','10',rev)
assert stats['N'][0]==[0,13,0,2]
for j in range(10):grade(3,'N')
call('open')
assert stats['N'][0]==[10,13,1,2] and len(stats['N'][1].split(','))==3
begin('N')
grade(0,'N');call('open')
assert stats['N'][0]==[10,13,1,2]
grade(3,'N');grade(3,'N');grade(1,'N');call('open')
assert stats['N'][0]==[13,13,2,2] and not stats['N'][1]
print('13/13 with direct Master, requeue and restart',stats)
db.execute('delete from event');db.execute('delete from s')
call('counts','20','10',rev)
for n in range(10):grade(3,'N')
assert id=='DONE'
call('next',rev)
for n in range(10):grade(3,'N')
call('open')
assert stats['N'][0]==[20,20,2,2] and not stats['N'][1] and not stats['R'][1]
print('all direct Master, native next and reopen',stats)
print('PASS')
