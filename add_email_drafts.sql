CREATE TABLE IF NOT EXISTS public.email_drafts (
    draftid integer GENERATED ALWAYS AS IDENTITY PRIMARY KEY,
    userid integer NOT NULL REFERENCES public."User"(userid) ON DELETE CASCADE,
    recipient text NOT NULL,
    subject text NOT NULL,
    body text NOT NULL,
    calendar_date date
);

CREATE INDEX IF NOT EXISTS email_drafts_userid_idx ON public.email_drafts (userid);
