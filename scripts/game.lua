local WIDTH = 800
local GROUND = 400
local SIZE = 40

local player = {
    x = 80,
    y = GROUND - SIZE,
    vy = 0,
    grounded = true,
    previous_jump = false
}

function calculate_score(stars)
    return stars * 10
end

function game_update(dt, left, right, jump)
    dt = math.max(0, math.min(dt, 0.05))

    local direction = 0

    if left then
        direction = direction - 1
    end

    if right then
        direction = direction + 1
    end

    player.x = player.x + direction * 210 * dt

    player.x = math.max(0,
        math.min(player.x, WIDTH - SIZE))

    if jump and not player.previous_jump
        and player.grounded then

        player.vy = -360
        player.grounded = false
    end

    player.vy = player.vy + 850 * dt

    if jump and player.vy > 85 then
        player.vy = 85
    end

    player.y = player.y + player.vy * dt

    if player.y >= GROUND - SIZE then
        player.y = GROUND - SIZE
        player.vy = 0
        player.grounded = true
    end

    player.previous_jump = jump

    return player.x, player.y
end
