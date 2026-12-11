-- Auto bunnyhop (Lua version)
-- Jumps automatically while moving on ground, clears IN_JUMP in air.

local IN_JUMP = 2

function OnCreateMove()
    local me = GetLocal()
    if not me or not me:IsAlive() then
        return
    end

    local vx, vy = me:GetVelocity()
    local flSpeedSqr = vx * vx + vy * vy

    if flSpeedSqr > 2500 and me:IsOnGround() then
        AddButtons(IN_JUMP)
    else
        RemoveButtons(IN_JUMP)
    end
end
