CREATE TABLE IF NOT EXISTS levels
(
    code TEXT PRIMARY KEY,
    name TEXT NOT NULL,
    level_file TEXT NOT NULL,
    uploader TEXT NOT NULL,
    created_at INTEGER NOT NULL,
    plays INTEGER NOT NULL DEFAULT 0,
    likes INTEGER NOT NULL DEFAULT 0,
    dislikes INTEGER NOT NULL DEFAULT 0,
    delete_key_hash TEXT
);

CREATE INDEX IF NOT EXISTS levels_by_date ON levels (created_at DESC);
CREATE INDEX IF NOT EXISTS levels_by_uploader ON levels (uploader, created_at);
CREATE INDEX IF NOT EXISTS levels_by_score ON levels ((likes - dislikes) DESC, created_at DESC);

CREATE TABLE IF NOT EXISTS votes
(
    code TEXT NOT NULL,
    voter TEXT NOT NULL,
    value INTEGER NOT NULL,
    PRIMARY KEY (code, voter)
);
