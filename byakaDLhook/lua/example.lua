-- byakaDLhook Lua API example
-- Scripts are loaded from the "lua" folder next to the DLL.
-- Define OnCreateMove() to run every CreateMove tick.

-- Available globals:
--   Print(...)
--   GetLocal()            -> player or nil
--   GetTargets()          -> table of enemy players
--   SetAngles(pitch, yaw, roll)
--   AimAt(x, y, z)
--   GetButtons() / AddButtons(bits) / RemoveButtons(bits)
--   GetTickCount() / GetTime()
--   tick / time
-- Player methods:
--   IsAlive(), GetHealth(), IsOnGround(), GetOrigin(), GetEye(), GetVelocity()

function OnCreateMove()
    -- Example: nothing by default.
    -- local me = GetLocal()
    -- if me and me:IsAlive() then
    --     local targets = GetTargets()
    --     if #targets > 0 then
    --         local x, y, z = targets[1]:GetEye()
    --         AimAt(x, y, z)
    --     end
    -- end
end
