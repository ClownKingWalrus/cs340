CREATE TABLE IF NOT EXISTS public.deleted_emails (
    userid integer NOT NULL REFERENCES public."User"(userid) ON DELETE CASCADE,
    messageid integer NOT NULL REFERENCES public.messages(messageid) ON DELETE CASCADE,
    PRIMARY KEY (userid, messageid)
);
