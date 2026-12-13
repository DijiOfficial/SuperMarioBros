import editorData from '../../../SuperMarioBros/Resources/data/editor.json';
import tilesData from '../../../SuperMarioBros/Resources/data/tiles.json';
import worldData from '../../../SuperMarioBros/Resources/data/world.json';

const LEVEL_FILE_FORMAT = 'SuperMarioBrosLevel';
const LEVEL_FILE_VERSION = 1;
const CODE_ALPHABET = 'ABCDEFGHJKLMNPQRSTUVWXYZ23456789';
const CODE_LENGTH = 6;
const HOUR_IN_MS = 60 * 60 * 1000;
const KNOWN_TILE_IDS = new Set(tilesData.tiles.map((tile) => tile.id));
const FORBIDDEN_NAME_CHARACTERS = '\\/:*?"<>|';

export default
{
    async fetch(request, env)
    {
        const corsHeaders = GetCorsHeaders(request, env);
        if (request.method === 'OPTIONS')
            return new Response(null, { status: 204, headers: corsHeaders });

        try
        {
            const response = await Route(request, env);
            for (const [name, value] of Object.entries(corsHeaders))
                response.headers.set(name, value);

            return response;
        }
        catch (error)
        {
            console.error(error);
            return JsonResponse({ error: 'Server error' }, 500, corsHeaders);
        }
    }
};

async function Route(request, env)
{
    const url = new URL(request.url);
    const parts = url.pathname.split('/').filter((part) => part.length > 0);

    if (parts[0] !== 'levels' || parts.length > 3)
        return JsonResponse({ error: 'Not found' }, 404);

    if (parts.length === 1 && request.method === 'GET')
        return ListLevels(request, url, env);

    if (parts.length === 1 && request.method === 'POST')
        return UploadLevel(request, env);

    if (parts.length === 2 && request.method === 'GET')
        return GetLevel(parts[1].toUpperCase(), env);

    if (parts.length === 2 && request.method === 'DELETE')
        return DeleteLevel(request, parts[1].toUpperCase(), env);

    if (parts.length === 3 && parts[2] === 'vote' && request.method === 'PUT')
        return VoteOnLevel(request, parts[1].toUpperCase(), env);

    return JsonResponse({ error: 'Not found' }, 404);
}

async function ListLevels(request, url, env)
{
    const levelsPerPage = Number(env.LEVELS_PER_PAGE);
    const page = Math.max(0, Number.parseInt(url.searchParams.get('page') ?? '0', 10) || 0);
    const order = url.searchParams.get('sort') === 'top' ? '(levels.likes - levels.dislikes) DESC, levels.created_at DESC' : 'levels.created_at DESC';
    const voter = env.IP_SALT ? await GetVisitorHash(request, env) : '';

    const { results } = await env.DB
        .prepare(`SELECT levels.code, levels.name, levels.plays, levels.likes, levels.dislikes, levels.created_at, votes.value AS my_vote
                  FROM levels LEFT JOIN votes ON votes.code = levels.code AND votes.voter = ?
                  ORDER BY ${order} LIMIT ? OFFSET ?`)
        .bind(voter, levelsPerPage + 1, page * levelsPerPage)
        .all();

    return JsonResponse(
    {
        levels: results.slice(0, levelsPerPage).map((level) => (
        {
            code: level.code,
            name: level.name,
            plays: level.plays,
            likes: level.likes,
            dislikes: level.dislikes,
            myVote: level.my_vote ?? 0,
            createdAt: level.created_at
        })),
        hasMore: results.length > levelsPerPage
    });
}

async function VoteOnLevel(request, code, env)
{
    if (!env.IP_SALT)
        return JsonResponse({ error: 'Server is not configured' }, 500);

    let vote;
    try
    {
        vote = (await request.json()).vote;
    }
    catch
    {
        return JsonResponse({ error: 'Invalid vote' }, 400);
    }

    if (vote !== 1 && vote !== -1 && vote !== 0)
        return JsonResponse({ error: 'Invalid vote' }, 400);

    const level = await env.DB.prepare('SELECT code FROM levels WHERE code = ?').bind(code).first();
    if (level === null)
        return JsonResponse({ error: 'Level not found' }, 404);

    const voter = await GetVisitorHash(request, env);
    const voteStatement = vote === 0
        ? env.DB.prepare('DELETE FROM votes WHERE code = ? AND voter = ?').bind(code, voter)
        : env.DB.prepare('INSERT INTO votes (code, voter, value) VALUES (?, ?, ?) ON CONFLICT (code, voter) DO UPDATE SET value = excluded.value').bind(code, voter, vote);

    await env.DB.batch(
    [
        voteStatement,
        env.DB.prepare(`UPDATE levels SET likes = (SELECT COUNT(*) FROM votes WHERE code = ?1 AND value = 1),
                                          dislikes = (SELECT COUNT(*) FROM votes WHERE code = ?1 AND value = -1)
                        WHERE code = ?1`).bind(code)
    ]);

    const counts = await env.DB.prepare('SELECT likes, dislikes FROM levels WHERE code = ?').bind(code).first();
    return JsonResponse({ code, likes: counts.likes, dislikes: counts.dislikes, myVote: vote });
}

async function GetLevel(code, env)
{
    const level = await env.DB.prepare('SELECT level_file FROM levels WHERE code = ?').bind(code).first();
    if (level === null)
        return JsonResponse({ error: 'Level not found' }, 404);

    await env.DB.prepare('UPDATE levels SET plays = plays + 1 WHERE code = ?').bind(code).run();
    return new Response(level.level_file, { headers: { 'Content-Type': 'application/json' } });
}

async function UploadLevel(request, env)
{
    if (!env.IP_SALT)
        return JsonResponse({ error: 'Server is not configured' }, 500);

    const declaredLength = Number(request.headers.get('Content-Length') ?? '0');
    if (declaredLength > editorData.levelFileMaxBytes)
        return JsonResponse({ error: 'Level file is too big' }, 413);

    const fileText = await request.text();
    if (fileText.length > editorData.levelFileMaxBytes)
        return JsonResponse({ error: 'Level file is too big' }, 413);

    const validation = ValidateLevelFile(fileText);
    if (validation.error)
        return JsonResponse({ error: validation.error }, 400);

    const uploader = await GetVisitorHash(request, env);
    const recentUploads = await env.DB
        .prepare('SELECT COUNT(*) AS count FROM levels WHERE uploader = ? AND created_at > ?')
        .bind(uploader, Date.now() - HOUR_IN_MS)
        .first();

    if (recentUploads.count >= Number(env.UPLOADS_PER_HOUR))
        return JsonResponse({ error: 'Too many uploads, try again later' }, 429);

    const deleteKey = CreateDeleteKey();
    const deleteKeyHash = await HashText(deleteKey);
    for (let attempt = 0; attempt < 5; ++attempt)
    {
        const code = CreateCode();
        const result = await env.DB
            .prepare('INSERT OR IGNORE INTO levels (code, name, level_file, uploader, created_at, delete_key_hash) VALUES (?, ?, ?, ?, ?, ?)')
            .bind(code, validation.levelName, fileText, uploader, Date.now(), deleteKeyHash)
            .run();

        if (result.meta.changes === 1)
            return JsonResponse({ code, deleteKey }, 201);
    }

    return JsonResponse({ error: 'Server error' }, 500);
}

async function DeleteLevel(request, code, env)
{
    const authorization = request.headers.get('Authorization') ?? '';
    if (authorization.startsWith('Bearer ') === false)
        return JsonResponse({ error: 'Not allowed' }, 403);

    const key = authorization.slice('Bearer '.length);
    const isAdmin = Boolean(env.ADMIN_KEY) && key === env.ADMIN_KEY;
    if (isAdmin === false)
    {
        const level = await env.DB.prepare('SELECT delete_key_hash FROM levels WHERE code = ?').bind(code).first();
        if (level === null)
            return JsonResponse({ error: 'Level not found' }, 404);

        if (!level.delete_key_hash || level.delete_key_hash !== await HashText(key))
            return JsonResponse({ error: 'Not allowed' }, 403);
    }

    const [result] = await env.DB.batch(
    [
        env.DB.prepare('DELETE FROM levels WHERE code = ?').bind(code),
        env.DB.prepare('DELETE FROM votes WHERE code = ?').bind(code)
    ]);
    return result.meta.changes === 1 ? JsonResponse({ deleted: code }) : JsonResponse({ error: 'Level not found' }, 404);
}

function ValidateLevelFile(fileText)
{
    let fileData;
    try
    {
        fileData = JSON.parse(fileText);
    }
    catch
    {
        return { error: 'This is not a level file' };
    }

    if (!IsObject(fileData) || fileData.format !== LEVEL_FILE_FORMAT)
        return { error: 'This is not a level file' };

    if (fileData.version !== LEVEL_FILE_VERSION)
        return { error: 'Unsupported level file version' };

    if (typeof fileData.level !== 'string' || !IsObject(fileData.maps) || !IsObject(fileData.maps[fileData.level]))
        return { error: 'Level file is damaged' };

    const mapNames = Object.keys(fileData.maps);
    if (mapNames.length > editorData.levelFileMaxMaps)
        return { error: 'Level file has too many areas' };

    for (const mapName of mapNames)
    {
        if (!IsValidMapName(mapName))
            return { error: 'Level file has an invalid area name' };

        const mapData = fileData.maps[mapName];
        if (!IsObject(mapData) || !IsObject(mapData.info) || typeof mapData.tiles !== 'string')
            return { error: 'Level file is damaged' };

        const tilesError = GetTilesError(mapData.tiles);
        if (tilesError)
            return { error: tilesError };
    }

    const levelType = fileData.maps[fileData.level].info.type;
    if (levelType !== undefined && levelType !== 'Level')
        return { error: 'Level file does not contain a level' };

    return { levelName: fileData.level };
}

function GetTilesError(levelText)
{
    const lines = levelText.split('\n').map((line) => line.replace(/\r$/, '')).filter((line) => line.length > 0);
    if (lines.length !== worldData.maxLevelHeight)
        return 'Level file has the wrong level height';

    let columns = -1;
    for (const line of lines)
    {
        const tiles = line.split(' ').filter((tile) => tile.length > 0);
        if (tiles.some((tile) => !/^\d{3}$/.test(tile) || !KNOWN_TILE_IDS.has(Number(tile))))
            return 'Level file has an unknown tile';

        if (columns !== -1 && tiles.length !== columns)
            return 'Level file rows have different lengths';

        columns = tiles.length;
    }

    if (columns < 1 || columns > editorData.levelFileMaxColumns)
        return 'Level file is too wide';

    return null;
}

function IsValidMapName(name)
{
    if (name.length === 0 || name.length > editorData.levelNameMaxLength)
        return false;

    return [...name].every((character) => character >= ' ' && character <= '~' && !FORBIDDEN_NAME_CHARACTERS.includes(character));
}

function IsObject(value)
{
    return typeof value === 'object' && value !== null && !Array.isArray(value);
}

function CreateCode()
{
    const bytes = crypto.getRandomValues(new Uint8Array(CODE_LENGTH));
    return [...bytes].map((byte) => CODE_ALPHABET[byte % CODE_ALPHABET.length]).join('');
}

function CreateDeleteKey()
{
    const bytes = crypto.getRandomValues(new Uint8Array(24));
    return [...bytes].map((byte) => byte.toString(16).padStart(2, '0')).join('');
}

async function GetVisitorHash(request, env)
{
    return HashText((request.headers.get('CF-Connecting-IP') ?? 'unknown') + env.IP_SALT);
}

async function HashText(text)
{
    const digest = await crypto.subtle.digest('SHA-256', new TextEncoder().encode(text));
    return [...new Uint8Array(digest)].map((byte) => byte.toString(16).padStart(2, '0')).join('');
}

function GetCorsHeaders(request, env)
{
    const origin = request.headers.get('Origin') ?? '';
    const allowedOrigins = env.ALLOWED_ORIGINS.split(',');
    if (!allowedOrigins.includes(origin))
        return {};

    return {
        'Access-Control-Allow-Origin': origin,
        'Access-Control-Allow-Methods': 'GET, POST, PUT, DELETE, OPTIONS',
        'Access-Control-Allow-Headers': 'Content-Type, Authorization',
        'Vary': 'Origin'
    };
}

function JsonResponse(body, status = 200, headers = {})
{
    return new Response(JSON.stringify(body), { status, headers: { 'Content-Type': 'application/json', ...headers } });
}
