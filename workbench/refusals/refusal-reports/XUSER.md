# XUSER: the user object is the weave's own
Kind: the weave's own answer (OWN by ExCorvus's decision, docs\SEQUENCE.md 202-205)

1. The log lines (MEASURED, port 01:35)
   - line 27: "[xgameruntime] QueryApiImpl: provider {01acd177-91f9-4763-a38e-ccbb55ce32e0} interface
     {01acd177-91f9-4763-a38e-ccbb55ce32e0} - XUser: the weave's own object, answering as Windows does on an account
     with no Xbox user"
   - line 28: "[xgameruntime] XUser, method +0x108: be told when a user changes - taken, a token given (no user
     changes, so no call back)"
   - lines 917-922: add a user (options 0x1) "completing with success (the local Windows user)"; its result "the
     local Windows user handed over"; the user's id, local number 1, duplicate, close.
   - lines 948-952: the second interface {cef4fac0-...}; "a user's name (component 0, room 21) - the Windows
     account's name, 5 characters"; not a guest; "the local player: an ordinary adult who may"; age group adult.
   - lines 965-979: fifteen privileges asked (185, 188, 189, 190, 196, 198, 203, 207, 208, 209, 220, 247, 252, 254,
     255), each "had (the local player, an ordinary adult)".

2. How often, in which runs (MEASURED)
   - The same lines in the same order in all three runs (boot1 169-170, 1192-1249; boot2 169-170, 2810-2815,
     5004-5028). Each method is logged once (the code logs a method the first time only).
   - No method of the user answered "not implemented" in these runs.

3. What the program asks
   - `QueryApiImpl` for the two user pairs, then: be told when a user changes (+0x108), add the default user
     silently (+0x38, options 0x1) and its result (+0x40), the user's id, local number, name, guest, age group, and
     its privileges (+0xa0).

4. Where it asks from
   - The lines carry no return address (see 12). RECORD FINDINGS 2747-2770: the program adds the user silently and
     asks nothing more of the user when that fails.

5. What the program does with the answer (RECORD)
   - With a user handed over it goes on to the name, age and privileges (MEASURED in the order of the log). With
     "no user" (the answer of 2026-11-28 morning) it asked nothing more (FINDINGS 2764). The age group: the program
     keeps 1 to 3 and makes anything else 0 (CODE comment 408-409, fn 0x3db13a0).

6. The Windows twin
   - Windows' own runtime gives both user interfaces on every account (CODE comment 80-82, MEASURED 2026-11-28).
     Windows itself: on this account "add the default user" would be answered with the account's Xbox user (a sign
     in); on a local account with no Xbox user it completes with 0x89245106, no user (FINDINGS 2752-2755, 3246).
   - ExCorvus's rule: the user never passes to Windows on her account. The way to Windows exists only for an account
     named in WHIWHI_XUSER_ACCOUNT, and only when the process really runs as it (CODE 1387-1450, 2065-2078).

7. What the weave answers, and where (CODE weave\xgameruntime.cpp)
   - 2060-2085: both pairs answered by the weave's own objects (`user::object`), Windows' runtime is not asked.
   - 199-211: the user is the Windows account signed in on this PC, with the local number 1; its name is the Windows
     account's name (217-226, GetUserNameW).
   - 246-278: adding a user is begun on the program's own block with Windows' base object and completed with
     success; the result hands the local user over.
   - 388-445: `player_may`: age group 3 (adult), every privilege had, reason 0. `WHIWHI_PLAYER_MAY_NOT=1` gives the
     earlier answers (age unknown, every privilege refused, reason 2).
   - 479: the change notice is taken and a token given; it never calls back (item NEVER).

8. Why (CODE 199-204, 388-393; RECORD FINDINGS 3262, 4133)
   - ExCorvus 2026-11-28: "the answer needs to be 'someone is there' but needs to refer to it being locally logged
     in"; 2026-11-29: "it is about the player". The Windows console always has its user signed in when the program
     starts.

9. Is there a fix already?
   - This object is itself the answer decided; used in both ways of starting.
   - CODE: the header comment 78-88 still describes the older answer ("the weave gives that same answer", completing
     with 0x89245106, no user); the code since 2026-11-28 evening completes with success (199-204, 246-278). The
     log line 27 also still says "answering as Windows does on an account with no Xbox user" (2082). Both texts say
     less than the code does.

10. The record
   - FINDINGS 2747-2770, 3246-3261, 3262-3280, 4133 (the player); docs\SEQUENCE.md 202-205;
     docs\console-libs\xgameruntime.md 24.

11. Port only? (MEASURED)
   - No. The same in all three runs.

12. Data points still missing
   - No return address on these lines: which functions of the program ask is not logged.
   - What the program does with each privilege "had" is not read. By the public list of privileges the fifteen
     numbers are online abilities (multiplayer, communication, cloud saves and the like) (INFERENCE, list not read
     here). WORK\net_yes\CHECK-WINDOWS-YES.md notes that "had" will meet real calls once the network passes.
   - The user's name is the PC's account name: the program may show it or write it into its own files (not seen).

13. At the source, or stacked?
   - AT THE SOURCE: answered where the program first asks for the user (QueryApiImpl), by decision. Not laid on top
     of another fix.
   - Stacked only in its texts: the header comment and the log line still name the older answer (see 9).
