-- RC4. A plan is derived from committed first exposures and due dates.
-- A direct Master has firstday=-1, fresh=0 in RC2. Count it on its event day.
local function plan(c,scalar)
    local function get(k) return scalar("SELECT val FROM k WHERE key='"..k.."'") end
    local d=tonumber(get("qd"))
    assert(d and d==floor((os.time()+18000)/86400))
    c.day=d
    assert(get("rev")==c.rev and tonumber(get("mask"))==c.mask and get("custom")=="")
    local queue=get("queue")
    local first=queue:match("^%d+")
    assert((c.done and queue=="") or (c.id and first==c.id))
    local g,limit=tonumber(c.group),tonumber(c.daily)
    local selected="(w.mask & "..c.mask..")<>0"
    local from=" FROM word w LEFT JOIN s ON s.id=w.id WHERE "
    local function list(sql)
        local csv=scalar("SELECT coalesce(group_concat(id,','),'') FROM ("..sql..")")
        local t={}
        for id in csv:gmatch("%d+") do t[#t+1]=id end
        return t
    end
    local seen=list("SELECT e.id FROM event e JOIN s ON s.id=e.id WHERE e.d="..d..
        " AND (s.firstday="..d.." OR s.firstday=-1) GROUP BY e.id ORDER BY min(e.rowid)")
    local pending_new=list("SELECT w.id"..from..selected.." AND master=0 AND due<="..d.." AND firstday="..d.." ORDER BY w.id")
    local review=list("SELECT w.id"..from..selected.." AND master=0 AND due<="..d.." AND firstday<"..d.." ORDER BY (miss>0) DESC,due,w.id")
    local reviewed=tonumber(scalar("SELECT count(*) FROM s JOIN (SELECT DISTINCT id FROM event WHERE d="..d..") t ON t.id=s.id WHERE firstday>=0 AND firstday<"..d.." AND (master=1 OR due>"..d..")"))
    local fresh=list("SELECT w.id"..from..selected.." AND s.id IS NULL ORDER BY w.id LIMIT "..max(g,limit))
    local number,waiting={},{}
    for i,id in ipairs(seen) do number[id]=i end
    for _,id in ipairs(pending_new) do waiting[id]=true end
    local function task(label,done,total,items)
        local partial=done<total and done%g or 0
        local n=min(g-partial,#items)
        local order,allowed,used={},{},{}
        for _,id in ipairs(items) do allowed[id]=true end
        local function add(id)
            if allowed[id] and not used[id] and #order<n then
                order[#order+1]=id;used[id]=true
            end
        end
        for id in queue:gmatch("%d+") do add(id) end
        for _,id in ipairs(items) do add(id) end
        return {label=label,done=done,total=total,groups=done==total and ceil(total/g) or floor(done/g),
            goal=ceil(total/g),within=partial,span=partial+n,q=table.concat(order,",")}
    end
    local new,extra={},{}
    local nDone,xDone=0,0
    local allWaiting=list("SELECT id FROM s WHERE firstday="..d.." AND master=0 AND due<="..d)
    local unfinished={}
    for _,id in ipairs(allWaiting) do unfinished[id]=true end
    for i,id in ipairs(seen) do
        if i<=limit then
            if waiting[id] then new[#new+1]=id elseif not unfinished[id] then nDone=nDone+1 end
        else
            if waiting[id] then extra[#extra+1]=id elseif not unfinished[id] then xDone=xDone+1 end
        end
    end
    local left=min(#fresh,max(0,limit-#seen))
    for i=1,left do new[#new+1]=fresh[i] end
    c.N=task("新词",nDone,nDone+#new,new)
    c.R=task("复习",reviewed,reviewed+#review,review)
    c.complete=c.N.q=="" and c.R.q==""
    c.nativeNext=c.done and c.more and (#review>=g or (#review==0 and nDone%g==0 and #new>=g))
    local ongoing=get("mode")=="2" and first and #seen>=limit
    if ongoing then
        for id in queue:gmatch("%d+") do
            if not number[id] then extra[#extra+1]=id end
        end
    end
    c.extraStarted=ongoing or #extra>0
    if not c.extraStarted and c.complete and limit>0 and #seen>=limit then
        for i=1,min(#fresh,g) do extra[i]=fresh[i] end
    end
    c.X=task("额外",xDone,xDone+#extra,extra)
    if not c.extraStarted then
        c.X.within=0;c.X.span=#extra;c.X.q=table.concat(extra,",")
    end
    if ongoing then c.X.q=queue;c.X.span=c.X.within+#extra end
    c.queue=queue
    c.mode=get("mode")
    local parts={}
    for _,b in ipairs(bits) do
        local expr="(w.mask & "..b..")<>0"
        parts[#parts+1]="sum("..expr..")"
        parts[#parts+1]="sum(CASE WHEN "..expr.." AND master=1 THEN 1 ELSE 0 END)"
    end
    c.decks={}
    for total,known in scalar("SELECT "..table.concat(parts,"||','||")..from.."1"):gmatch("(%d+),(%d+)") do
        c.decks[#c.decks+1]={total,known}
    end
    assert(#c.decks==8 and get("rev")==c.rev)
end
local function snapshot(c)
    local db=require("lua-ljsqlite3/init").open("/mnt/us/yohaku-study-01/study.sqlite","ro")
    local ok=pcall(plan,c,function(sql) return assert(db:rowexec(sql)) end)
    db:close()
    return ok
end
