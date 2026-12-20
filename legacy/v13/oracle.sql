-- The physical source position resolves ties within each trace.
WITH ordered AS (
    SELECT lag(a) OVER w AS prev_a, a, lead(a) OVER w AS next_a
    FROM events
    WINDOW w AS (PARTITION BY c ORDER BY stamp, pos)
)
SELECT prev_a, a, next_a, count(*)
FROM ordered
GROUP BY prev_a, a, next_a;
