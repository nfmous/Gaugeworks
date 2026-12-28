-- VISE owns the complete 16-byte entity handles. Only send scalar m/s.
local vehicles = require("vehicle_helpers")
local emit = vise.events.emit
local function read(name, signature, ...)
    local ok, value = pcall(vise.native.call, name, signature, ...)
    if ok then return value end
    return nil
end

local function drivingSpeed(car, ped)
    if read("VEHICLE::GET_PED_IN_VEHICLE_SEAT", "h,i32->h", car, -1) ~= ped then return -3 end
    if read("ANIMSCENE::_IS_CUTSCENE_PLAYING", "->b") == true
        or read("CAMERA::IS_GAMEPLAY_CAM_RENDERING", "->b") == false then return -4 end
    local ok, speed = vehicles.get_speed_mps(car)
    return if ok and speed == speed and math.abs(speed) < math.huge then math.abs(speed) else -2
end

-- Game model, its stock top speed in the game's performance table (MPH), and the
-- top speed of the real car it resembles (MPH). Edit the last number to taste.
-- Cars not listed use the plugin's general curve.
local CARS = {
    { "thrax", 171.3, 236 }, -- Bugatti Divo
    { "emerus", 161.7, 208 }, -- McLaren Senna
    { "vitello", 159.7, 217 }, -- Lamborghini Aventador
    { "tempesta", 158.8, 202 }, -- Lamborghini Huracan
    { "gauntlet4", 155.4, 199 }, -- Dodge Challenger SRT Hellcat
    { "furia", 154.7, 218 }, -- Pininfarina Battista
    { "comet7", 152.5, 198 }, -- Porsche 911 (992)
    { "italirsx", 151.5, 211 }, -- Ferrari SF90 Stradale
    { "zorrusso", 149.3, 205 }, -- Italdesign Zerouno
    { "infernus2", 143.6, 202 }, -- Lamborghini Diablo
    { "neon", 143.2, 161 }, -- Porsche Taycan
    { "coquette4", 142.8, 194 }, -- Chevrolet Corvette C8
    { "raiden", 138.2, 155 }, -- Tesla Model S
    { "cheetah2", 136.5, 180 }, -- Ferrari Testarossa
    { "vstr", 136.4, 200 }, -- Cadillac CTS-V
    { "jugular", 136.4, 200 }, -- Jaguar XE SV Project 8
    { "vigero3", 136.4, 198 }, -- Chevrolet Camaro ZL1
    { "cypher", 134.1, 155 }, -- BMW M2
    { "paragon", 131.7, 207 }, -- Bentley Continental GT
    { "dominator9", 131.7, 155 }, -- Ford Mustang (S650)
    { "carbonizzare", 131.1, 211 }, -- Ferrari F12berlinetta
    { "carbonrs", 130.5, 186 }, -- Ducati 1199 Panigale
    { "coquette", 128.9, 181 }, -- Chevrolet Corvette C7
    { "banshee", 128.9, 190 }, -- Dodge Viper
    { "toros", 128.0, 190 }, -- Lamborghini Urus
    { "double", 126.9, 186 }, -- Honda CBR1000RR
    { "windsor2", 126.6, 155 }, -- Rolls-Royce Dawn
    { "schafter3", 126.1, 155 }, -- Mercedes-Benz E-Class AMG
    { "coquette2", 125.1, 142 }, -- Chevrolet Corvette C2
    { "dominator7", 123.5, 153 }, -- Ford Mustang SVT Cobra
    { "dominator", 122.1, 155 }, -- Ford Mustang
    { "baller8", 119.0, 155 }, -- Range Rover
    { "drafter", 118.7, 155 }, -- Audi RS 5
    { "astron", 118.7, 164 }, -- Maserati Levante
    { "vectre", 118.1, 168 }, -- Lexus RC F
    { "elegy", 117.3, 156 }, -- Nissan Skyline GT-R
    { "buffalo", 116.7, 155 }, -- Dodge Charger
    { "jubilee", 115.8, 155 }, -- Rolls-Royce Cullinan
    { "stanier", 106.6, 129 }, -- Ford Crown Victoria
    { "blista2", 107.0, 125 }, -- Honda CR-X
    { "mesa", 105.7, 112 }, -- Jeep Wrangler
    { "futo", 103.3, 120 }, -- Toyota AE86
    { "dubsta", 99.6, 137 }, -- Mercedes-Benz G-Class
}
-- One plain number per car: game speed in tenths, then four digits of real speed.
local specs = {}
for _, car in CARS do
    local ok, id = pcall(vise.mm3_64, car[1])
    if ok and type(id) == "string" then
        specs[string.lower(id)] = math.floor(car[2] * 10 + 0.5) * 10000 + car[3]
    end
end
local function carModel(car)
    local id = read("ENTITY::GET_ENTITY_MODEL", "h->u64", car)
    return if type(id) == "string" then string.lower(id) else nil
end

-- Electric cars, which have no engine to draw: those known by name, any car with a single
-- gear, and any car that is switched on and standing without its motor turning. A car
-- whose engine idles is not one, whatever its gears say.
local ELECTRIC = {}
for _, name in { "voltic", "voltic2", "khamelion", "surge", "tezeract", "cyclone", "cyclone2", "raiden", "neon", "imorgon",
    "iwagen", "omnisegt", "virtue", "powersurge", "coureur", "buffalo5", "envisage", "vivanite", "inductor", "caddy",
    "caddy2", "caddy3", "airtug" } do
    local ok, id = pcall(vise.mm3_64, name)
    if ok and type(id) == "string" then ELECTRIC[string.lower(id)] = true end
end
local electric = { model = nil, value = 0, still = 0, sure = {} }
local function isElectric(car, model)
    if model == electric.model then return electric.value end
    local raw = read("ENTITY::GET_ENTITY_MODEL", "h->u64", car)
    -- Cars only: asked about a helicopter, the game crashes inside this and freezes.
    local single = read("VEHICLE::IS_THIS_MODEL_A_CAR", "u64->b", raw) == true
        and read("VEHICLE::_GET_NUM_AVAILABLE_VEHICLE_GEARS", "h->i32", car) == 1
    electric.model, electric.still = model, 0
    electric.value = electric.sure[model] or (if ELECTRIC[model] or single then 1 else 0)
    return electric.value
end

-- Planes and helicopters (1) and boats (2), looked up once for each model.
local craft = { model = nil, kind = 0, plane = 0, sent = -1, age = 0 }
local function craftOf(car, model)
    if model == craft.model then return end
    local raw = read("ENTITY::GET_ENTITY_MODEL", "h->u64", car)
    local class = read("VEHICLE::GET_VEHICLE_CLASS", "h->i32", car)
    local function is(name) return read(name, "u64->b", raw) == true end
    craft.model = model
    craft.plane = if class == 16 or is("VEHICLE::IS_THIS_MODEL_A_PLANE") then 1 else 0
    craft.kind = if craft.plane == 1 or class == 15 or is("VEHICLE::IS_THIS_MODEL_A_HELI") then 1
        elseif class == 14 or is("VEHICLE::IS_THIS_MODEL_A_BOAT") or is("VEHICLE::_IS_THIS_MODEL_A_JETSKI") then 2
        else 0
end
local function sendCraft(car, dt)
    craft.age += dt
    if craft.kind == craft.sent and craft.age < (if craft.kind == 1 then 0.05 else 0.25) then return end
    craft.sent, craft.age = craft.kind, 0
    if craft.kind ~= 1 then emit("speedometer.v1.craft", tostring(craft.kind)) return end
    -- Only aircraft are asked how high they are.
    local ok, _, _, z = pcall(vise.native.call, "ENTITY::GET_ENTITY_COORDS", "h,b->v3", car, true)
    local ground = read("ENTITY::GET_ENTITY_HEIGHT_ABOVE_GROUND", "h,b->f32", car, false)
    -- The bone -1 is the whole vehicle.
    local moving, _, _, up = pcall(vise.native.call, "ENTITY::GET_ENTITY_VELOCITY", "h,i32->v3", car, -1)
    emit("speedometer.v1.craft", string.format("1 %.1f %.1f %.2f %d", if ok and type(z) == "number" then z else 1e9,
        if type(ground) == "number" then ground else 1e9, if moving and type(up) == "number" then up else 1e9, craft.plane))
end

local function listenIdle(car, speed, dt)
    local model = electric.model
    if not model or ELECTRIC[model] or electric.sure[model] then return end
    local rpm = read("VEHICLE::GET_VEHICLE_ENVEFF_SCALE", "h->f32", car)
    if type(rpm) ~= "number" or speed > 0.3 or read("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING", "h->b", car) ~= true then
        electric.still = 0
        return
    end
    electric.still = if rpm >= 0 and rpm < 100 then electric.still + dt else 0
    if rpm >= 300 then electric.sure[model] = 0 elseif electric.still > 3 then electric.sure[model] = 1 end
    local sure = electric.sure[model]
    if sure and sure ~= electric.value then
        electric.value = sure
    end
end

-- For the icons: the engine's condition and the fuel (0 to 1, or -1 when not known) and
-- the handbrake, and whether the engine runs, all from the game's own functions.
local status = { sent = "", age = 0, slow = 1, health = -1, fuel = -1 }
local function part(value)
    return if type(value) == "number" and value >= 0 and value <= 1.001 then math.min(value, 1) else -1
end
local function sampleStatus(car, speed, dt)
    status.age += dt
    status.slow += dt
    if status.slow >= 0.25 then
        listenIdle(car, speed, status.slow)
        status.slow = 0
        status.health = part(read("VEHICLE::GET_VEHICLE_ENGINE_HEALTH", "h->f32", car))
        local capacity, level = buffer.create(16), buffer.create(16)
        buffer.writef32(level, 0, -1)
        read("VEHICLE::_GET_VEHICLE_PETROL_CAPACITY_AND_LEVEL", "h,buf,buf->", car, capacity, level)
        local whole = buffer.readf32(capacity, 0)
        status.fuel = if whole > 0 then part(buffer.readf32(level, 0) / whole) else -1
    end
    local brake = read("VEHICLE::_IS_VEHICLE_HANDBRAKE_ON", "h->b", car) == true
    local on = read("VEHICLE::GET_IS_VEHICLE_ENGINE_RUNNING", "h->b", car)
    local running = if on == true then 1 elseif on == false then 0 else -1
    local text = string.format("%.3f %.3f %d %d", status.health, status.fuel, if brake then 1 else 0, running)
    if text ~= status.sent or status.age >= 0.4 then
        emit("speedometer.v1.status", text)
        status.sent, status.age = text, 0
    end
end

-- Engine RPM. The native's name is wrong: on 1.0.2.1 it returns engine RPM, or -1
-- (see ViseHelpers.vehicle_rpm). Nothing reports the redline, so each model's is
-- learned: a guess at first, then the highest revs seen once it has shifted up a
-- few times. Learned values are kept between sessions.
local GUESS, FLOOR, SHIFTS = 6500, 5000, 3
local rpmTopic = "speedometer.v1.rpm"
local revs = { model = nil, peak = 0, shifts = 0, last = 0, high = 0, awake = false, saved = 0, sent = -1 }
local function forgetCar()
    if revs.model and (revs.peak > revs.saved + 50 or revs.dirty) then
        pcall(vise.storage.set, "revs:" .. revs.model, { peak = math.floor(revs.peak), shifts = revs.shifts })
    end
    revs = { model = nil, peak = 0, shifts = 0, last = 0, high = 0, awake = false, saved = 0, sent = revs.sent }
end
local function watchRevs(model)
    forgetCar()
    revs.model = model
    local ok, known = pcall(vise.storage.get, "revs:" .. model)
    if ok and type(known) == "table" and type(known.peak) == "number" and type(known.shifts) == "number" then
        revs.peak = math.clamp(known.peak, 0, 20000)
        revs.shifts, revs.saved = known.shifts, revs.peak
    end
end
-- Revs times 100000 plus the redline, or -1 when there is no engine speed to show.
local function sampleRevs(car, speed)
    local rpm = read("VEHICLE::GET_VEHICLE_ENVEFF_SCALE", "h->f32", car)
    if type(rpm) ~= "number" or not (rpm >= 0 and rpm <= 20000) then return -1 end
    -- Until the engine has turned at a believable speed this may not be RPM at all.
    revs.awake = revs.awake or rpm >= 300
    if not revs.awake then return -1 end
    -- Two samples in a row, so a single spike cannot set the redline.
    revs.peak = math.max(revs.peak, math.min(rpm, revs.last))
    -- An upshift: revs fall well below their recent high while still moving.
    revs.high = math.max(revs.high - 20, rpm)
    if revs.high > 2500 and rpm < revs.high * 0.8 then
        if speed > 8 and revs.shifts < SHIFTS then
            revs.shifts += 1
            revs.dirty = true
        end
        revs.high = rpm
    end
    revs.last = rpm
    local redline = math.max(if revs.shifts >= SHIFTS then FLOOR else GUESS, revs.peak)
    return math.floor(rpm + 0.5) * 100000 + math.floor(redline + 0.5)
end
local function sendRevs(value)
    if value ~= revs.sent or value >= 0 then emit(rpmTopic, value) end
    revs.sent = value
end

local carTopic = "speedometer.v1.car"
local lastSpec, specAge = nil, 0
local last, age, seated = nil, 0, false
local topic = "speedometer.v1.mps"
-- Controller for the settings menu: raw buttons go to the plugin, one bit each in
-- the order below, then the left stick's four directions, then the pad's family.
local input = vise.input
local PAD = { "DPAD_UP", "DPAD_DOWN", "DPAD_LEFT", "DPAD_RIGHT", "A", "B", "X", "Y",
    "LB", "RB", "LT", "RT", "LS", "RS", "VIEW", "START" }
local FAMILY = { xbox = 1, dualsense = 2, dualshock = 3, nintendo = 4, generic = 5 }
local padTopic = "speedometer.v1.pad"
local pad = { family = 0, checked = 1, sent = -1, age = 0 }
-- Game actions on those buttons, off while the menu is open. From VISE's
-- ui_kit_game.luau (hashes) and status-hud.luau (D-pad names).
local BLOCK = {
    0x4CF871D0, 0x0F39B3D4, 0x972F8D1E, 0xE8342FF2, 0x580C4473, 0xF1301666,
    0xAC4BD4F1, 0xD9D0E1C0, 0x8FFC75D6, 0xCEFD9220, 0x07CE1E61, 0xF84FA74F,
    0xB2F377E8, 0xE30CD707, 0xDE794E3E, 0xDB096B85, 0x06052D11, 0x7DCA9C75,
    0xB73BCA77, 0xF19BE385, 0x9469BE68, 0xCEE12B50, 0xD0842EDF, 0xF78D7337,
    0x7F8D09B8, 0x9959A6F0, 0xF8982F00, 0xF63A17F9, 0x26A18F47, 0x09A92B8B,
    0xF6BB7378, 0x424BD2D2, 0xFEFAB9B4, 0x63A0D258, 0x65D24C98, 0x22E0F7E7,
    0x9785CE13, 0x889A626F, 0x4D8FB4C1, 0xFDA83190,
}
for _, name in {
    "PHONE_RESPOND", "SCRIPT_PAD_UP", "HUD_QUICK_SELECT_TOGGLE_FLASHLIGHT", "HUD_QUICK_SELECT_AUDIO_UP",
    "GAME_MENU_UP_ALT", "VEH_HEADLIGHT", "VEH_SELECT_NEXT_WEAPON", "VEH_ROOF",
    "VEH_GRAPPLING_HOOK", "VEH_TOGGLE_HOOK_ATTACH", "VEH_TRAIN_DECOUPLE", "VEH_FLY_SELECT_NEXT_WEAPON",
    "VEH_FLY_VERTICAL_FLIGHT_MODE", "SHOP_MENU_RIGHT", "GAME_MENU_INCREASE_AMOUNT", "GAME_MENU_INCREASE_SLIDER",
    "MAP_MENU_RIGHT", "SCRIPT_PAD_RIGHT", "ACTIVITY_SHOW_SCOREBOARD", "HUD_QUICK_SELECT_TRAY_RIGHT",
    "GAME_MENU_RIGHT_ALT", "VEH_INDICATOR_RIGHT", "SCRIPT_PAD_DOWN", "HUD_QUICK_SELECT_AUDIO_DOWN",
    "GAME_MENU_DOWN_ALT", "ITEM_HAND_SWAP", "VEH_NEXT_RADIO", "VEH_SHUFFLE",
    "VEH_TOGGLE_EXTERIOR", "VEH_DRIVE_ASSIST", "SHOP_MENU_LEFT", "GAME_MENU_DECREASE_AMOUNT",
    "GAME_MENU_DECREASE_SLIDER", "MAP_MENU_LEFT", "SCRIPT_PAD_LEFT", "HUD_QUICK_SELECT_TRAY_LEFT",
    "GAME_MENU_LEFT_ALT", "VEH_RADIO_ON_OFF", "WEAPON_HOMING_NEW_TARGET", "VEH_INDICATOR_LEFT",
} do
    table.insert(BLOCK, vise.joaat("INPUT_" .. name))
end
local menuHold = 0
vise.events.on("speedometer.v1.menu", function(open)
    menuHold = if open == 1 then 0.6 else 0 -- repeated while it stays open
end)
local function ask(f, ...)
    local ok, value = pcall(f, ...)
    return if ok then value else nil
end
local function padTick(dt)
    pad.checked += dt
    if pad.checked >= 0.5 then
        pad.checked = 0
        pad.family = if ask(input.pad_connected) == true then FAMILY[ask(input.pad_type)] or 5 else 0
    end
    local value = 0
    if pad.family > 0 then
        for i, name in PAD do
            if ask(input.pad_is_down, name) == true then value += 2 ^ (i - 1) end
        end
        local x, y = ask(input.pad_axis, "LX") or 0, ask(input.pad_axis, "LY") or 0
        if math.max(math.abs(x), math.abs(y)) > 0.6 then
            local way = if math.abs(y) >= math.abs(x) then (if y > 0 then 0 else 1) else (if x < 0 then 2 else 3)
            value += 2 ^ (16 + way)
        end
        value += pad.family * 2 ^ 20
    end
    pad.age += dt
    if value ~= pad.sent or pad.age >= 0.5 then
        emit(padTopic, value)
        pad.sent, pad.age = value, 0
    end
    if menuHold > 0 then
        menuHold -= dt
        if pad.family > 0 then
            for _, action in BLOCK do
                read("PAD::DISABLE_CONTROL_ACTION", "i32,u32,b->", 0, action, false)
            end
        end
    end
end

-- Names for the info line, in the game's own words and language. The game gives a
-- label (a hash) for each and VISE looks up its text. Sent together, one per line:
-- street, county, make, full name, model name.
local infoTopic = "speedometer.v1.info"
local COUNTY = 1 -- area types: 0 state, 1 county, 2 district, 5 neighborhood
local info = { model = nil, make = "", full = "", name = "", street = "", county = "",
    offRoad = 0, noCounty = 0, age = 1, labels = {} }
local function labelText(label)
    if type(label) ~= "number" or label == 0 then return "" end
    local known = info.labels[label]
    if known then return known end
    local bytes = buffer.create(256)
    local size = read("VISE::_GET_TEXT_LABEL", "u32,buf,i32->i32", label, bytes, 256)
    if type(size) ~= "number" or size < 1 or size > 255 then return "" end
    -- Drop the game's ~formatting~ codes and anything that would break the line format.
    local words = string.gsub(string.gsub(buffer.readstring(bytes, 0, size), "~[^~]*~", ""), "%c", " ")
    info.labels[label] = words
    return words
end
-- A road carries an ID, not a text label. The game keeps tables from ID to label, one
-- per loaded map piece, and its own location display looks them up in the function at
-- LOOKUP (build 1.0.2.1). This follows the same steps with VISE's checked memory reads.
-- The plugin sends the game's base address. If the code there is not exactly the
-- expected one, streets stay blank.
local LOOKUP, TABLES = 0x2B06D20, 0x7BD458C -- offsets from the game's base address
local CODE = "56575385c90f84910000008b055bd80c054885c00f8482000000488b154fd80c05"
-- The game's list of on-screen messages, its mission panel and that panel's title
-- (build 1.0.2.1). The code that uses them is checked first, as above; if it differs,
-- only the phone and calls count.
local QUEUE, PANEL = 0x9E249B0, 0x9E24DE0 -- where the pointers to them are kept
local PANEL_CODE = {
    { 0x44CF280, "89ca488b0d575b95054885c9" }, -- shows or hides the panel's notice
    { 0x2396B10, "564883ec3038919d010000" }, -- where that is stored
    { 0x22D33E0, "488b05091ab507c3" }, -- the title
    { 0x1390610, "488b059943a908c3" }, -- the messages
    { 0x225D367, "8b913c140000ffca7834488b8140140000" }, -- how many, and where their list is
    { 0x225D38C, "807a53007507c5f82e424c" }, -- one message: its time left
    { 0x225D449, "488b86401400004489f1488b1cc8807b5000" }, -- and whether it is up
    { 0x225D570, "8b433048634b48" }, -- and its number and type
}
local roads = { base = nil, ready = false, labels = {}, missed = nil, wait = 0 }
local function peek(address, size)
    local ok, bytes = pcall(vise.memory.read, address, size)
    return if ok and bytes then bytes else nil
end
local function pointer(bytes, offset)
    return buffer.readu32(bytes, offset) + buffer.readu32(bytes, offset + 4) * 4294967296
end
vise.events.on("speedometer.v1.base", function(base)
    if type(base) ~= "number" or base == roads.base then return end
    roads.base = base
    local code, hex = peek(base + LOOKUP, #CODE // 2), {}
    for i = 1, if code then #CODE // 2 else 0 do
        hex[i] = string.format("%02x", buffer.readu8(code, i - 1))
    end
    roads.ready = table.concat(hex) == CODE
    roads.panel = true
    for _, check in PANEL_CODE do
        local bytes = peek(base + check[1], #check[2] // 2)
        for i = 1, #check[2] // 2 do
            if not bytes or string.format("%02x", buffer.readu8(bytes, i - 1)) ~= string.sub(check[2], i * 2 - 1, i * 2) then
                roads.panel = false
                break
            end
        end
    end
end)
local function findLabel(id)
    local head = peek(roads.base + TABLES, 12) -- how many tables, then where their list is
    if not head then return 0 end
    local count, list = math.min(buffer.readu32(head, 0), 4096), pointer(head, 4)
    for first = 0, count - 1, 512 do
        local size = math.min(512, count - first)
        local pointers = peek(list + first * 8, size * 8)
        if not pointers then return 0 end
        for i = 0, size - 1 do
            local map = peek(pointer(pointers, i * 8) + 0x30, 16)
            local slots = if map then buffer.readu32(map, 0) else 0 -- a power of two
            if map and slots > 0 then
                local at = bit32.band(id, slots - 1)
                for _ = 1, math.min(slots, 256) do
                    local entry = peek(pointer(map, 8) + at * 32, 12)
                    local key = if entry then buffer.readu32(entry, 0) else 0
                    if entry and key == id then return buffer.readu32(entry, 8) end
                    if key == 0 then break end
                    at = bit32.band(at + 1, slots - 1)
                end
            end
        end
    end
    return 0
end
local function streetText(id)
    if not roads.ready or type(id) ~= "number" or id == 0 then return "" end
    local label = roads.labels[id]
    if not label then
        if roads.missed == id and roads.wait > 0 then return "" end
        label = findLabel(id)
        if label == 0 then roads.missed, roads.wait = id, 2 else roads.labels[id] = label end
    end
    return labelText(label)
end
local function nameCar(model)
    info.model = model
    local makeLabel = read("VEHICLE::_GET_VEHICLE_MAKE_NAME_HASH_FROM_MODEL", "u64->u32", model)
    local nameLabel = read("VEHICLE::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL", "u64->u32", model)
    local make, name = labelText(makeLabel), labelText(nameLabel)
    info.make, info.name = make, name
    local hasMake = make == "" or string.sub(name, 1, #make + 1) == make .. " "
    info.full = if name == "" then make elseif hasMake then name else make .. " " .. name
end
local function sampleInfo(car, dt)
    info.age += dt
    if info.age < 0.5 then return end
    local passed = info.age
    info.age = 0
    local model = read("ENTITY::GET_ENTITY_MODEL", "h->u64", car)
    if type(model) == "string" and (model ~= info.model or info.name == "") then nameCar(model) end
    -- Junctions have gaps between roads, so a name stays for 3 seconds after it.
    local street = 0
    roads.wait -= passed
    local ok, x, y, z = pcall(vise.native.call, "ENTITY::GET_ENTITY_COORDS", "h,b->v3", car, true)
    if ok and x and y and z then
        local road, crossing = buffer.create(16), buffer.create(16)
        read("PATH::GET_STREET_NAME_AT_COORD", "v3,buf,buf->", x, y, z, road, crossing)
        street = buffer.readu32(road, 0)
    end
    local words = streetText(street)
    info.offRoad = if words ~= "" then 0 else info.offRoad + passed
    if words ~= "" or info.offRoad > 3 then info.street = words end
    -- The area record is four 32-bit values: id, name label, 0, type.
    local area, county = buffer.create(32), 0
    if read("PLAYER::_GET_CURRENT_PLAYER_SCRIPT_AREA_OF_TYPE", "buf,i32->b", area, COUNTY) == true then
        county = buffer.readu32(area, 4)
    end
    words = labelText(county)
    info.noCounty = if words ~= "" then 0 else info.noCounty + passed
    if words ~= "" or info.noCounty > 3 then info.county = words end
    emit(infoTopic, table.concat({ info.street, info.county, info.make, info.full, info.name }, "\n"))
end

-- Things that cover the speedometer: the phone and calls. VISE knows when the phone's
-- home screen is up and where; the rest are the game's own checks (read-only, checked
-- in the code of build 1.0.2.1).
local coverTopic = "speedometer.v1.cover"
local phone = if type(vise.gameui) == "table" and type(vise.gameui.phone) == "table" then vise.gameui.phone else {}
local cover = { sent = "", age = 0, since = {} }
-- Counts only after it has been off, and for 3 minutes at most, so a check that turns
-- out to mean something else cannot hide the speedometer for good.
local function rises(name, on, dt)
    if not on then cover.since[name] = 0 return false end
    local since = cover.since[name]
    if not since then return false end
    cover.since[name] = since + dt
    return since < 180
end
-- Whatever the game puts up: it keeps one list of messages (mission titles, banners,
-- notices, texts), each with a type from 0 to 13 and a mark while it is on the screen.
-- Being in a mission does not count. The list does not say where on the screen, so
-- types known to be elsewhere are skipped here.
local ELSEWHERE = { [4] = true } -- 4: tips, top left
local LONGEST = 20 -- seconds; anything up for longer is part of the screen, not a pop-up
local popup = { age = 0, times = {}, notice = 0, up = false }
local function messagesUp(passed)
    local at = peek(roads.base + QUEUE, 8)
    local queue = if at then pointer(at, 0) else 0
    local head = if queue ~= 0 then peek(queue + 0x143C, 12) else nil
    if not head then popup.times = {} return false end
    local count, up, times = math.min(buffer.readu32(head, 0), 32), false, {}
    local list = if count > 0 then peek(pointer(head, 4), count * 8) else nil
    for i = 0, if list then count - 1 else -1 do
        local message = peek(pointer(list, i * 8) + 0x30, 0x21)
        if message and buffer.readu8(message, 0x20) == 1 then
            local id, kind = buffer.readu32(message, 0), buffer.readu32(message, 0x18)
            local time = popup.times[id]
            times[id] = (time or 0) + passed
            if times[id] <= LONGEST and not ELSEWHERE[kind] then up = true end
        end
    end
    popup.times = times
    return up
end
local function popupTick(dt)
    popup.age += dt
    if popup.age < 0.05 then return end
    local passed = popup.age
    popup.age = 0
    popup.up = false
    if not roads.panel then return end
    popup.up = messagesUp(passed)
    -- The mission panel has a notice of its own.
    local at = peek(roads.base + PANEL, 8)
    local flags = if at and pointer(at, 0) ~= 0 then peek(pointer(at, 0) + 0x197, 0x26) else nil
    if flags then
        local live = buffer.readu8(flags, 0x25) == 1 and buffer.readu32(flags, 0x21) == 0
        local function flag(offset) return live and buffer.readu8(flags, offset - 0x197) == 1 end
        local notice = flag(0x1A5)
        popup.notice = if notice then popup.notice + passed else 0
        if notice and popup.notice <= LONGEST then popup.up = true end
    end
end
local function coverTick(ped, dt)
    local open = phone.is_open ~= nil and ask(phone.is_open) == true
    local call = if phone.call_state then ask(phone.call_state) else nil
    local calling = type(call) == "table" and (call.is_on_call == true or call.state == "ringing" or call.state == "connected")
    local inHand = read("MOBILE::_IS_PED_MOBILE_PHONE_ACTIVE", "h->b", ped)
    local byCall, byHand = rises("call", calling, dt), rises("hand", inHand == true, dt)
    local text = "0"
    if open or byCall or byHand then
        local ok, x, y, w, h = pcall(phone.screen_rect or error)
        -- Without a place it counts as covering everything.
        text = if ok and x and y and w and h then string.format("%.4f %.4f %.4f %.4f", x, y, w, h) else "0 0 1 1"
    end
    -- The plugin finds where a message is by itself; this is for when it cannot.
    if popup.up then text = (if text == "0" then "0 0 0 0" else text) .. " 1" end
    cover.age += dt
    if text ~= cover.sent or (text ~= "0" and cover.age >= 0.25) then
        emit(coverTopic, text)
        cover.sent, cover.age = text, 0
    end
end

-- Drawing beneath the game's interface. The plugin keeps pages of ready-made letters and
-- a list of pieces per frame at an address it sends; both are only read here. Pages
-- become pictures, pieces become the game's own sprites at a draw order below its HUD.
local SPRITE = "0x9F47B86CD5A28148" -- GRAPHICS::_DRAW_SCRIPT_SPRITE_WITH_UV
local SPRITE_SIG = "u64,u32,f32,f32,f32,f32,f32,i32,i32,i32,i32,f32,f32,f32,f32->"
local DRAW_ORDER = "0xE374C7EB303387C6" -- GRAPHICS::SET_SCRIPT_GFX_DRAW_ORDER: 0-2 below the HUD, 4 normal
local FRAME_COUNT = "0x030EFF3E882056A7" -- MISC::GET_FRAME_COUNT
local under = { at = 0, pics = {}, frame = -1, seq = 0, stale = 0, off = false, serial = 0 }
vise.events.on("speedometer.v1.board", function(at) under.at = tonumber(at) or 0 end)
local function underOff(why)
    under.off = true
    vise.log("Gaugeworks: drawing under pop-ups is off, " .. tostring(why))
end
local function underPages(head)
    local budget, listed, ready = 48, {}, {}
    for i = 0, 15 do
        local at = 16 + i * 24
        local id, w, h, bytes = buffer.readu32(head, at), buffer.readu32(head, at + 4), buffer.readu32(head, at + 8), buffer.readu32(head, at + 12)
        if id == 0 or w > 1024 or h > 1024 or bytes ~= w * h * 4 or bytes == 0 then continue end
        listed[id] = true
        local pic = under.pics[id]
        if not pic then
            pic = { pixels = buffer.create(bytes), got = 0, bytes = bytes, gone = 0 }
            under.pics[id] = pic
        end
        local from = buffer.readu32(head, at + 16) + buffer.readu32(head, at + 20) * 4294967296
        while pic.pixels and pic.got < bytes and budget > 0 do
            local size = math.min(4096, bytes - pic.got)
            local part = peek(from + pic.got, size)
            if not part then break end
            buffer.copy(pic.pixels, pic.got, part)
            pic.got += size
            budget -= 1
        end
        if pic.pixels and pic.got == bytes then
            under.serial += 1
            local name = string.format("speedometer_%d_%d_%d", id, under.serial, math.random(1, 1000000000))
            local ok, key, why = pcall(vise.gameui.picture_rgba, name, w, h, pic.pixels)
            pic.pixels = nil
            if not ok or type(key) ~= "string" then underOff(if ok then why else key) return ready end
            pic.key, pic.hash = key, vise.joaat(name)
        end
        if pic.key then table.insert(ready, id) end
    end
    for id, pic in under.pics do -- kept a little longer: the game may still be showing it
        pic.gone = if listed[id] then 0 else pic.gone + 1
        if pic.gone > 30 then
            if pic.key then pcall(vise.gameui.picture_release, pic.key) end
            under.pics[id] = nil
        end
    end
    return ready
end
local function underDraw(seq)
    local at = under.at + 400 + (seq % 4) * 15208
    local head = peek(at, 8)
    if not head or buffer.readu32(head, 0) ~= seq then return false end
    local count, call, W = math.min(buffer.readu32(head, 4), 380), vise.native.call, 102
    local parts = {}
    for first = 0, count - 1, W do
        local part = peek(at + 8 + first * 40, math.min(W, count - first) * 40)
        if not part then return false end
        table.insert(parts, part)
    end
    -- Written over while it was read: the next tick has a whole one.
    head = peek(at, 8)
    if not head or buffer.readu32(head, 0) ~= seq then return false end
    if count == 0 then return true end
    local f32, u8 = buffer.readf32, buffer.readu8
    local ok, why = pcall(function()
        call(DRAW_ORDER, "i32->", 2)
        for i = 0, count - 1 do
            local part, o = parts[i // W + 1], i % W * 40
            local pic = under.pics[buffer.readu32(part, o + 36)]
            if pic and pic.key then
                call(SPRITE, SPRITE_SIG, pic.key, pic.hash, f32(part, o), f32(part, o + 4), f32(part, o + 8), f32(part, o + 12), 0,
                    u8(part, o + 32), u8(part, o + 33), u8(part, o + 34), u8(part, o + 35),
                    f32(part, o + 16), f32(part, o + 20), f32(part, o + 24), f32(part, o + 28))
            end
        end
    end)
    pcall(call, DRAW_ORDER, "i32->", 4) -- shared with other mods: always put back
    if not ok then underOff(why) end
    return ok
end
local function underTick(dt)
    if under.off or under.at == 0 or not (vise.gameui and vise.gameui.picture_rgba) or not vise.native.available() then return end
    local head = peek(under.at, 400)
    if not head or buffer.readstring(head, 0, 8) ~= "SPDUNDR1" then under.at = 0 return end
    local ready = underPages(head)
    if under.off then return end
    local seq = buffer.readu32(head, 8)
    under.stale = if seq == under.seq then under.stale + dt else 0
    under.seq = seq
    -- A sprite lasts one game frame, and one frame can have two ticks.
    local frame = read(FRAME_COUNT, "->i32")
    if frame == nil or frame ~= under.frame then
        under.frame = frame
        if seq ~= 0 and under.stale < 0.3 and not underDraw(seq) then return end
    end
    if not under.off then emit("speedometer.v1.under", math.max(seq, 1) .. " " .. table.concat(ready, " ")) end
end

-- The car being driven, for the plugin to read its gear: its handle as hex digits.
local ride = { topic = "speedometer.v1.vehicle", age = 0, sent = "" }
local function sendRide(car, dt)
    ride.age += dt
    if car ~= ride.car then
        ride.car = car
        ride.hex = if car then (string.gsub(car, ".", function(c) return string.format("%02x", string.byte(c)) end)) else ""
    end
    if ride.hex == ride.sent and (ride.hex == "" or ride.age < 0.2) then return end
    ride.sent, ride.age = ride.hex, 0
    emit(ride.topic, ride.hex)
end

vise.on_tick(function(dt)
    underTick(dt)
    if input and input.pad_connected then padTick(dt) end
    popupTick(dt)
    age += dt
    if not seated and age < 0.1 then return end
    local ped = read("PLAYER::PLAYER_PED_ID", "->h")
    local car = if ped and vise.native.handle_valid(ped) then vehicles.current_vehicle(ped) else nil
    seated = car ~= nil
    if seated then coverTick(ped, dt) elseif cover.sent ~= "0" then
        emit(coverTopic, "0")
        cover.sent = "0"
    end
    specAge += dt
    if not seated or specAge >= 0.5 or lastSpec == 0 then
        local model = if seated then carModel(car) else nil
        if model ~= revs.model then
            if model then watchRevs(model) else forgetCar() end
        end
        if model then craftOf(car, model) end
        local spec = if model then specs[model] or 0 else 0
        if spec ~= lastSpec or specAge >= 0.5 then
            emit(carTopic, spec)
            emit("speedometer.v1.electric", if model then isElectric(car, model) else 0)
            lastSpec, specAge = spec, 0
        end
    end
    local value = if seated then drivingSpeed(car, ped) else -1
    if value >= 0 then sampleInfo(car, dt) else info.age = 1 end
    if value >= 0 then sampleStatus(car, value, dt) else status.slow, status.sent = 1, "" end
    if value >= 0 then sendCraft(car, dt) else craft.sent = -1 end
    sendRide(if value >= 0 then car else nil, dt)
    sendRevs(if value >= 0 then sampleRevs(car, value) else -1)
    if value ~= last or age >= 0.25 then
        emit(topic, value)
        last, age = value, 0
    end
end)
vise.on_unload(function()
    emit(topic, -1)
    emit(carTopic, 0)
    emit(ride.topic, "")
    emit(rpmTopic, -1)
    emit(padTopic, 0)
    emit(coverTopic, "0")
    for _, pic in under.pics do
        if pic.key then pcall(vise.gameui.picture_release, pic.key) end
    end
    forgetCar()
end)

