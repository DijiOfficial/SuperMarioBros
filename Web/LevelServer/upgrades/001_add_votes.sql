ALTER TABLE levels ADD COLUMN likes INTEGER NOT NULL DEFAULT 0;
ALTER TABLE levels ADD COLUMN dislikes INTEGER NOT NULL DEFAULT 0;

CREATE INDEX IF NOT EXISTS levels_by_score ON levels ((likes - dislikes) DESC, created_at DESC);

CREATE TABLE IF NOT EXISTS votes
(
    code TEXT NOT NULL,
    voter TEXT NOT NULL,
    value INTEGER NOT NULL,
    PRIMARY KEY (code, voter)
);
