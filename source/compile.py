import ctypes as c
lib=c.CDLL('/Applications/Parallels Desktop.app/Contents/Frameworks/liblua.1.dylib')
lib.luaL_newstate.restype=c.c_void_p
state=c.c_void_p(lib.luaL_newstate())
assert state
lib.lua_tolstring.restype=c.c_char_p
status=lib.luaL_loadfilex(state,b'main.lua',b't')
if status: raise ValueError(lib.lua_tolstring(state,-1,None))
lib.lua_close(state)
print('Local Lua source compilation OK')
