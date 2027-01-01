local function summary(c)
    local t=c[c.kind]
    return t.label.."已完成 "..ratio(t.groups,t.goal).." 组　·　"..ratio(t.done,t.total).." 词"
end
local function study(c,kind)
    local t=c[kind]
    assert(t and t.q~="")
    c.kind=kind
    c.groups,c.within,c.span=t.groups,t.within,t.span
    display(c,false)
end
local function launch(c,kind)
    if floor((os.time()+18000)/86400)~=c.day then request();return end
    local t=c[kind]
    if not t or t.q=="" then return end
    if c.queue==t.q and c.mode==(kind=="X" and "2" or "0") then study(c,kind);return end
    if c.done and c.nativeNext and (kind=="R" or (kind=="N" and c.R.q=="")) then
        request(c,"next",nil,nil,nil,kind,t.q);return
    end
    if c.done and kind=="X" and c.extra and not c.extraStarted then
        request(c,"extra",nil,nil,nil,kind,t.q);return
    end
    if not pcall(prepare,c,kind) then
        leave();message("分组未确认，已停止。请重新进入核对。若重复出现，请回退 RC3。")
        return
    end
    request(nil,nil,nil,nil,nil,kind,t.q)
end
receive=function(c,old,op,kind,expected)
    assert(snapshot(c))
    c.stats=true
    if kind then
        if c.queue~=expected or c[kind].q~=expected then home(c);return end
        study(c,kind)
    elseif old and op and op:match("^[0-3]$") and not c.done then
        assert(c.queue==c[old.kind].q)
        study(c,old.kind)
    else
        home(c)
    end
end
home=function(c)
    local L,B,H,R,bar,show=page()
    L(0,0,175,75,"‹ 返回",30,true)
    H(0,0,185,76,leave)
    L(185,0,225,75,"今日计划",34,true)
    L(410,0,190,75,"数量设置",29,true)
    H(410,0,190,76,function() counts(c) end)
    R(16,76,568,2)
    local function section(key,y)
        local t=c[key]
        L(19,y,132,53,t.label,34,true,false,true)
        L(141,y,205,53,ratio(t.groups,t.goal).." 组",27,true)
        L(347,y,238,53,ratio(t.done,t.total).." 词",28,true)
        bar(y+62,t.done,t.total)
        if t.q~="" then
            local caption=(t.within>0 and "继续" or "开始")..t.label.." · 第 "..(t.groups+1).." 组"
            B(14,y+89,572,87,caption,function() launch(c,key) end,key=="R" or c.R.q=="",34)
        else
            L(14,y+87,572,85,t.total>0 and t.label.."已完成" or key=="R" and "暂无到期复习" or c.daily=="0" and "只复习" or "暂无新词",30,true)
        end
    end
    section("R",95)
    R(16,284,568,1)
    section("N",300)
    local caption=c.complete and "今日学习已完成" or "每组 "..c.group.." 词"
    if c.X.done>0 then caption=caption.."　额外完成 "..c.X.done.." 词" end
    L(10,485,580,75,caption,32,true)
    B(14,567,572,94,"选择词库",function() pick(c,c.mask) end)
    if c.X.q~="" then
        B(14,675,572,100,c.extraStarted and "继续额外学习" or "额外学习新词",function() launch(c,"X") end,c.complete,36)
    else
        L(14,675,572,100,c.complete and "每组 "..c.group.." 词" or "完成今日计划后可额外学习",26)
    end
    show()
end
