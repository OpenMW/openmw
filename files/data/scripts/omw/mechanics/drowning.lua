local self = require('openmw.self')
local core = require('openmw.core')
local types = require('openmw.types')
local interfaces = require('openmw.interfaces')
local auxUtil = require('openmw_aux.util')

local Actor = types.Actor
local NPC = types.NPC
local Player = types.Player

-- Fixed for the lifetime of the script, so resolve it once here.
local isPlayer = Player.objectIsInstance(self)

local godMode = function() return false end
if isPlayer then
    -- openmw.debug is only allowed on player scripts
    godMode = function() return require('openmw.debug').isGodMode() end
end

-- openmw.ui is likewise player-only, and this script also runs on every NPC.
local ui = isPlayer and require('openmw.ui')

local fHoldBreathTime = core.getGMST('fHoldBreathTime')
local fSuffocationDamage = core.getGMST('fSuffocationDamage')
local WaterBreathing = core.magic.EFFECT_TYPE.WaterBreathing
local drownSound = 'drown'

local onDrownDamageHandlers = {}

-- Reused every tick rather than reallocated; unlike a combat hit, drowning
-- damage is applied on every frame the actor is out of breath.
local drownDamage = { damage = 0 }

local function getBreathTimer()
    local t = NPC._getBreathTimer(self)
    return t == -1 and fHoldBreathTime or t
end

local function isUnderwater()
    local waterLevel = self.cell and self.cell.waterLevel
    return waterLevel ~= nil and self.position.z < waterLevel
end

local function applyDrownDamage(dt)
    drownDamage.damage = fSuffocationDamage * dt
    if auxUtil.callEventHandlers(onDrownDamageHandlers, drownDamage) then return end
    if godMode() then return end

    local health = Actor.stats.dynamic.health(self)
    health.current = health.current - drownDamage.damage

    if isPlayer then
        ui._activateHitOverlay()
    end

    if not core.sound.isSoundPlaying(drownSound, self) then
        core.sound.playSound3d(drownSound, self)
    end
end

local function onUpdate(dt)
    if dt == 0 or Actor.isDead(self) then return end
    if not Actor.isInActorsProcessingRange(self) then return end

    local submerged = Actor._isSubmerged(self)
    local koUnderwater = Actor._isKnockedOut(self) and (isUnderwater() or Actor._isWalkingOnWater(self))
    local hasWaterBreathing = Actor.activeEffects(self):getEffect(WaterBreathing).magnitude ~= 0

    if (submerged or koUnderwater) and not hasWaterBreathing then
        local timeLeft
        if koUnderwater then
            timeLeft = 0
        else
            timeLeft = math.max(0, getBreathTimer() - dt)
        end
        NPC._setBreathTimer(self, timeLeft)

        if timeLeft == 0 then
            applyDrownDamage(dt)
        end

        if not isPlayer and timeLeft < fHoldBreathTime / 2 then
            -- The Breathe package is non-cancellable and self-completes once
            -- breath recovers above fHoldBreathTime / 2, so only (re)start it
            -- when it isn't already the active package.
            local active = interfaces.AI.getActivePackage()
            if not active or active.type ~= 'Breathe' then
                interfaces.AI.startPackage({ type = 'Breathe' })
            end
        end
    else
        NPC._setBreathTimer(self, fHoldBreathTime)
    end
end

return {
    --- Drowning interface
    -- @module Drowning
    -- @context local
    -- @usage local I = require('openmw.interfaces')
    --
    --I.Drowning.addOnDrownDamageHandler(function(drownDamage)
    --    -- Halve all drowning damage taken by this actor
    --    drownDamage.damage = drownDamage.damage / 2
    --end)

    interfaceName = 'Drowning',
    interface = {
        --- Interface version
        -- @field [parent=#Drowning] #number version
        version = 1,

        --- Add a new onDrownDamage handler for this actor.
        -- The handler is called as `handler(drownDamage)` just before drowning damage is
        -- applied, where `drownDamage` is a table with a `damage` field that the handler
        -- may modify. If the handler returns false, the remaining handlers are skipped and
        -- no damage, sound, or hit overlay is applied.
        -- Note that the table is reused between frames, so it must not be retained.
        -- @function [parent=#Drowning] addOnDrownDamageHandler
        -- @param #function handler The handler.
        addOnDrownDamageHandler = function(handler)
            onDrownDamageHandlers[#onDrownDamageHandlers + 1] = handler
        end,
    },

    engineHandlers = {
        onUpdate = onUpdate,
    },
}
