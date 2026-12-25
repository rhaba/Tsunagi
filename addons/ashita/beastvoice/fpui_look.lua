--[[
    FarplaneUI's look for voice_ui.lua: its dock's theme, followed as the player changes it.

    Added to BeastVoice for Tsunagi. Copyright (c) 2026 Spongeh, MIT (see LICENSE).

    The colours are FarplaneUI's own. The panel art and the font are read from its installed resources; nothing of them is
    copied here. Without FarplaneUI there, voice_ui.lua keeps its own look.
--]]

local look = {};

-- body: the window. line: headings and rules. pick: what's selected. on, knob: a switch that's on.
local function theme(folder, corner, c)
    local t = { folder = folder, corner = corner, colors = {} };
    for name, hex in pairs(c) do
        t.colors[name] = { math.floor(hex / 0x10000) / 255, math.floor(hex / 0x100) % 256 / 255, hex % 256 / 255 };
    end
    return t;
end

-- By FarplaneUI's name for each ([layout] dockTheme): Brass, Crystal, Metalworks, Whitegate, Phoenix Winter
local THEMES = {
    ember = theme('ember_dock', 1, { body = 0x141729, line = 0xE8C27A, pick = 0xD9773A, text = 0xFFFFFF, soft = 0xF2EBDD,
        muted = 0xB5A994, dim = 0x8C8270, slot = 0x0E1020, bad = 0xE5533A, field = 0x090B16 }),
    modern = theme('modern_dock', 1, { body = 0x0C1527, line = 0xD6CFB6, pick = 0x5DA4CE, text = 0xFFFFFF, soft = 0xDDE4EE,
        muted = 0xA9B0BD, dim = 0x737A88, slot = 0x070D1C, bad = 0xE5533A, field = 0x050914 }),
    metalworks = theme('metalworks_dock', 0, { body = 0x33383A, line = 0xC3C9CA, pick = 0xF0A08A, text = 0xF0EEE6, soft = 0xDEDFDA,
        muted = 0xBCC1BF, dim = 0xACB2B3, slot = 0x1B1E1F, bad = 0xFF8466, field = 0x141617 }),
    whitegate = theme('whitegate_dock', 0.4, { body = 0x2A1633, line = 0xFFCF6B, pick = 0xE9A52B, text = 0xF8F0E0, soft = 0xE8DCDD,
        muted = 0xCBB8CC, dim = 0xA793AB, slot = 0x180B1F, bad = 0xFF4D6D, field = 0x120716 }),
    winter = theme('winter_dock', 1, { body = 0x13212F, line = 0xD4E2EC, pick = 0x5CBDE9, text = 0xEEF6FB, soft = 0xD0DFEA,
        muted = 0xA3BCCF, dim = 0x8FA7BA, slot = 0x0B1520, bad = 0xFF7A6B, field = 0x070E16 }),
};
look.themes = THEMES;

local function read(path)
    local f = io.open(path, 'rb');
    if (f == nil) then return nil; end
    local text = f:read('*a');
    f:close();
    return text;
end

-- The theme FarplaneUI's settings file names, else nil
function look.of_ini(text)
    local section = '';
    for line in tostring(text or ''):gmatch('[^\r\n]+') do
        local s = line:match('^%s*%[([^%]]*)%]');
        if (s ~= nil) then
            section = s:lower();
        elseif (section == 'layout') then
            local v = line:match('^%s*[dD]ock[tT]heme%s*=%s*(.-)%s*$');
            if (v ~= nil) then return THEMES[v:lower()]; end
        end
    end
    return nil;
end

-- FarplaneUI's theme now, looked at every two seconds; nil when FarplaneUI isn't installed
local root, current, next_look = nil, nil, 0;
function look.now()
    if (os.clock() < next_look) then return current; end
    next_look = os.clock() + 2;
    root = root or (AshitaCore:GetInstallPath():gsub('[\\/]+$', '') .. '\\');
    local text = read(root .. 'config\\farplaneui\\farplaneui.ini');
    local f = io.open(root .. 'resources\\farplaneui\\ember_dock\\glass_panel_9slice.png', 'rb');
    if (f ~= nil) then f:close(); end
    current = f ~= nil and (look.of_ini(text) or THEMES.ember) or nil;
    return current;
end

-- A picture file as an ImGui texture (each tried once), else nil
local pictures = {};
local function picture(path)
    if (pictures[path] == nil) then
        pictures[path] = false;
        pcall(function()
            local ffi, d3d8 = require('ffi'), require('d3d8');
            local data = read(path);
            if (data == nil) then return; end
            local out = ffi.new('IDirect3DTexture8*[1]');
            if (ffi.C.D3DXCreateTextureFromFileInMemoryEx(d3d8.get_device(), data, #data, 0xFFFFFFFF, 0xFFFFFFFF, 1, 0,
                    ffi.C.D3DFMT_A8R8G8B8, ffi.C.D3DPOOL_MANAGED, ffi.C.D3DX_DEFAULT, ffi.C.D3DX_DEFAULT, 0, nil, nil, out) == ffi.C.S_OK) then
                local texture = d3d8.gc_safe_release(ffi.cast('IDirect3DTexture8*', out[0]));
                pictures[path] = { texture = texture, id = tonumber(ffi.cast('uint32_t', texture)) };
            end
        end);
    end
    return pictures[path] or nil;
end

-- The theme's panel over the rectangle, its border `border` wide: the art is 32 pixels with an 11 pixel border. False: no art
function look.panel(dl, t, x0, y0, x1, y1, border)
    local art = picture(root .. 'resources\\farplaneui\\' .. t.folder .. '\\glass_panel_9slice.png')
        or picture(root .. 'resources\\farplaneui\\ember_dock\\glass_panel_9slice.png');
    if (art == nil) then return false; end
    local xs, ys = { x0, x0 + border, x1 - border, x1 }, { y0, y0 + border, y1 - border, y1 };
    local uv = { 0, 11 / 32, 21 / 32, 1 };
    for r = 1, 3 do
        for c = 1, 3 do
            dl:AddImage(art.id, { xs[c], ys[r] }, { xs[c + 1], ys[r + 1] }, { uv[c], uv[r] }, { uv[c + 1], uv[r + 1] }, 0xFFFFFFFF);
        end
    end
    return true;
end

-- FarplaneUI's text font at `size` pixels, made the first time; nil when it can't be
local font, font_tried = nil, false;
function look.font(imgui, size)
    if (not font_tried) then
        font_tried = true;
        local path = root .. 'resources\\farplaneui\\ember_dock\\fonts\\Inter-Medium.ttf';
        local f = io.open(path, 'rb');
        if (f ~= nil) then
            f:close();
            local ok, made = pcall(imgui.AddFontFromFileTTF, path, size);
            font = ok and made or nil;
        end
    end
    return font;
end

return look;
