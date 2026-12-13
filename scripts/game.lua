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

local stars = {
    {x = 160, y = 380, collected = false},
    {x = 270, y = 325, collected = false},
    {x = 380, y = 380, collected = false},
    {x = 490, y = 320, collected = false},
    {x = 600, y = 380, collected = false},
    {x = 720, y = 325, collected = false}
}

local collected_count = 0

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

    for _, star in ipairs(stars) do
        if not star.collected then
            local dx = player.x + SIZE / 2 - star.x
            local dy = player.y + SIZE / 2 - star.y

            if dx * dx + dy * dy <= 30 * 30 then
                star.collected = true
                collected_count = collected_count + 1
            end
        end
    end

    return player.x, player.y,
           calculate_score(collected_count), stars
end
