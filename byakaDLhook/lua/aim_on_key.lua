-- Aim assist on key (Lua version)
-- Hold right mouse button (IN_ATTACK2 = 2048) to snap to nearest enemy eye.

local IN_ATTACK2 = 2048

function OnCreateMove()
    local me = GetLocal()
    if not me or not me:IsAlive() then
        return
    end

    if (GetButtons() & IN_ATTACK2) == 0 then
        return
    end

    local targets = GetTargets()
    local best, bestDist = nil, 1e12
    local lx, ly, lz = me:GetOrigin()

    for i = 1, #targets do
        local p = targets[i]
        local x, y, z = p:GetOrigin()
        local d = (x - lx) ^ 2 + (y - ly) ^ 2 + (z - lz) ^ 2
        if d < bestDist then
            best, bestDist = p, d
        end
    end

    if best then
        local x, y, z = best:GetEye()
        AimAt(x, y, z)
    end
end
