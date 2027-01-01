-- Only re-form a queue when the RC2 backend offered the wrong kind/size.
-- No schema changes. Only queue/mode/undo pointer/revision change in one transaction.
local function queueSQL(c,kind)
    local q=c[kind].q
    assert(q:match("^%d[%d,]*$") and #q<=500 and c.queue:match("^[%d,]*$") and c.rev:match("^%d+$"))
    local mode=kind=="X" and "2" or "0"
    local function test(key,value)
        assert(tostring(value):match("^[%d,]*$"))
        return " AND (SELECT val FROM k WHERE key='"..key.."')='"..value.."'"
    end
    local where=test("rev",c.rev)..test("qd",c.day)..test("mask",c.mask)..test("new",c.daily)..test("group",c.group)..test("queue",c.queue)
    return "UPDATE k SET val='"..q.."' WHERE key='queue'"..where,
        "UPDATE k SET val=CASE key WHEN 'u' THEN '' WHEN 'mode' THEN '"..mode.."' WHEN 'rev' THEN CAST(val AS INTEGER)+1 END WHERE key IN ('u','mode','rev')"
end
local function prepare(c,kind)
    local first,second=queueSQL(c,kind)
    local ffi=require("ffi")
    local lfs=require("lfs")
    assert(ffi.os=="Linux" and ffi.arch=="arm")
    if not pcall(ffi.typeof,"yb4_db*") then
        ffi.cdef[[
            typedef struct yb4_db yb4_db;
            int yb4_open(const char*,int,...) __asm__("open");
            int yb4_flock(int,int) __asm__("flock");
            int yb4_close(int) __asm__("close");
            int yb4_read(int,void*,unsigned) __asm__("read");
            int yb4_ver(void) __asm__("sqlite3_libversion_number");
            int yb4_connect(const char*,yb4_db**,int,const char*) __asm__("sqlite3_open_v2");
            int yb4_exec(yb4_db*,const char*,void*,void*,void*) __asm__("sqlite3_exec");
            int yb4_changes(yb4_db*) __asm__("sqlite3_changes");
            int yb4_finish(yb4_db*) __asm__("sqlite3_close");
        ]]
    end
    local sql=ffi.loadlib("sqlite3",0)
    assert(sql.yb4_ver()>=3032000)
    local base="/mnt/us/yohaku-study-01"
    local file=base.."/study.sqlite"
    local marker=base.."/study.id"
    assert(lfs.symlinkattributes(base,"mode")=="directory")
    for _,p in ipairs({marker,file}) do
        local a=assert(lfs.symlinkattributes(p))
        assert(a.mode=="file" and a.nlink==1)
    end
    local db=ffi.new("yb4_db*[1]")
    local buf=ffi.new("char[16]")
    local C=ffi.C
    local fd=C.yb4_open(marker,0x88800) -- ARM Linux O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK
    assert(fd>=0)
    local function update()
        assert(C.yb4_flock(fd,6)==0 and C.yb4_read(fd,buf,16)==14 and ffi.string(buf,14)=="YohakuStudy01\n")
        for name in lfs.dir(base) do
            local n=name:lower()
            assert(n~="study.sqlite-wal" and n~="study.sqlite-shm" and n~="study.sqlite-journal")
        end
        assert(sql.yb4_connect(file,db,0x01000002,nil)==0)
        local function exec(s) assert(sql.yb4_exec(db[0],s,nil,nil,nil)==0) end
        exec("PRAGMA trusted_schema=OFF; PRAGMA foreign_keys=ON; PRAGMA synchronous=EXTRA; PRAGMA fullfsync=ON; BEGIN IMMEDIATE")
        assert(c.day==floor((os.time()+18000)/86400))
        exec(first.." AND (SELECT application_id FROM pragma_application_id)=1497514801 AND (SELECT user_version FROM pragma_user_version)=2 AND (SELECT journal_mode FROM pragma_journal_mode)='delete' AND (SELECT synchronous FROM pragma_synchronous)=3 AND (SELECT trusted_schema FROM pragma_trusted_schema)=0 AND NOT EXISTS(SELECT 1 FROM sqlite_master WHERE type='trigger')")
        assert(sql.yb4_changes(db[0])==1)
        exec(second)
        assert(sql.yb4_changes(db[0])==3)
        exec("COMMIT")
    end
    local ok=pcall(update)
    -- sqlite3_close rolls back an uncommitted transaction. No statements retained.
    local closed=db[0]==nil or sql.yb4_finish(db[0])==0
    local released=C.yb4_close(fd)==0
    assert(ok and closed and released)
end
