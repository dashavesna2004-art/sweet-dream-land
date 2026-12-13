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

local platforms = {
    {x = 210, y = 345, w = 130, h = 18},
    {x = 390, y = 290, w = 150, h = 18},
    {x = 650, y = 345, w = 125, h = 18}
}

local stars = {
    {x = 160, y = 380, collected = false},
    {x = 270, y = 325, collected = false},
    {x = 380, y = 380, collected = false},
    {x = 490, y = 270, collected = false},
    {x = 600, y = 380, collected = false},
    {x = 720, y = 325, collected = false}
}

local collected_count = 0
local lives = 3
local invincible = 0
local status = "playing"

local enemies = {
    {x = 330, y = 368, min_x = 300,
     max_x = 450, vx = 65},

    {x = 580, y = 368, min_x = 550,
     max_x = 740, vx = -80}
}

for _, enemy in ipairs(enemies) do
    enemy.start_x = enemy.x
    enemy.start_vx = enemy.vx
end

function game_reset()
    player.x = 80
    player.y = GROUND - SIZE
    player.vy = 0
    player.grounded = true
    player.previous_jump = false

    collected_count = 0
    lives = 3
    invincible = 0
    status = "playing"

    for _, star in ipairs(stars) do
        star.collected = false
    end

    for _, enemy in ipairs(enemies) do
        enemy.x = enemy.start_x
        enemy.vx = enemy.start_vx
    end
end

function calculate_score(stars)
    return stars * 10
end

function game_update(dt, left, right, jump)
    dt = math.max(0, math.min(dt, 0.05))

    if status ~= "playing" then
        return player.x, player.y,
               calculate_score(collected_count),
               stars, platforms, enemies,
               lives, invincible, status
    end

    invincible = math.max(0, invincible - dt)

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

    local old_y = player.y

    player.vy = player.vy + 850 * dt

    if jump and player.vy > 85 then
        player.vy = 85
    end

    player.y = player.y + player.vy * dt
    player.grounded = false

    local landing_y = GROUND

    if player.vy >= 0 then
        for _, p in ipairs(platforms) do

            local overlap =
                player.x + SIZE > p.x and
                player.x < p.x + p.w

            local crossed =
                old_y + SIZE <= p.y and
                player.y + SIZE >= p.y

            if overlap and crossed then
                landing_y = math.min(landing_y, p.y)
            end
        end

        if player.y + SIZE >= landing_y then
            player.y = landing_y - SIZE
            player.vy = 0
            player.grounded = true
        end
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

    for _, enemy in ipairs(enemies) do
        enemy.x = enemy.x + enemy.vx * dt

        if enemy.x <= enemy.min_x then
            enemy.x = enemy.min_x
            enemy.vx = math.abs(enemy.vx)
        elseif enemy.x >= enemy.max_x then
            enemy.x = enemy.max_x
            enemy.vx = -math.abs(enemy.vx)
        end

        local collision =
            player.x + SIZE > enemy.x and
            player.x < enemy.x + 32 and
            player.y + SIZE > enemy.y and
            player.y < enemy.y + 32

        if collision and invincible <= 0 then
            lives = lives - 1
            invincible = 2

            player.vy = -220
            player.grounded = false

            if lives <= 0 then
                lives = 0
                status = "lost"
                break
            end
        end
    end

    if lives > 0 and collected_count == #stars then
        status = "won"
    end

    return player.x, player.y,
           calculate_score(collected_count),
           stars, platforms, enemies,
           lives, invincible, status
end
