# Client <-> Server Protocol

Transport: TCP via SFML (`sf::TcpSocket`). Each message is one `sf::Packet`
holding a single string: **`TYPE arg1 arg2 ...`** (space separated, no
argument contains spaces). SFML's packet framing means a message is always
received whole, so no custom delimiters are needed.

Squares are algebraic (`e2`). Board strings are 64 characters in the GUI
order (index 0 = a8 ... 63 = h1): `KQRBNP` white, `kqrbnp` black, `.` empty.

The server is the only authority in Online games. The client sends
*requests*; the board only changes when the server sends `STATE`.

## Client -> Server

| Message | Meaning |
|---|---|
| `HELLO <name>` | Set display name (sent right after connecting). |
| `FIND_GAME` | Enter matchmaking. |
| `CANCEL_FIND` | Leave matchmaking while waiting. |
| `MOVE <from> <to> [Q\|R\|B\|N]` | Request a move (promotion piece optional). |
| `RESIGN` | Resign the current game. |
| `OFFER_DRAW` | Offer a draw to the opponent. |
| `DRAW_ANSWER <ACCEPT\|DECLINE>` | Answer the opponent's offer. |
| `GOODBYE` | Polite disconnect. |

## Server -> Client

| Message | Meaning |
|---|---|
| `WELCOME <name>` | Sent on connect and after `HELLO` (proves it is a chess server). |
| `SEARCHING` | Client is now in the matchmaking queue. |
| `SEARCH_CANCELLED` | Search cancelled. |
| `GAME_START <WHITE\|BLACK> <whiteName> <blackName>` | Game created; first field = your colour. Followed by `STATE`. |
| `STATE <board64> <W\|B> <check 0\|1>` | Authoritative position, side to move, check flag. Sent to both players after every accepted move. |
| `MOVE_REJECTED <reason>` | `ILLEGAL_MOVE`, `NOT_YOUR_TURN`, `BAD_SQUARE`, `BAD_PROMOTION`, `PROMOTION_REQUIRED`, `NOT_IN_GAME`, `GAME_OVER`. Only to the sender. |
| `DRAW_OFFERED` | The opponent offers a draw (only to the opponent). |
| `DRAW_DECLINED` | Your offer was declined. |
| `GAME_OVER <WHITE\|BLACK\|DRAW> <reason>` | Reason: `CHECKMATE`, `STALEMATE`, `RESIGNATION`, `DRAW_AGREED`, `INSUFFICIENT_MATERIAL`, `FIFTY_MOVE_RULE`, `OPPONENT_DISCONNECTED`. |
| `ERROR <text>` | Message not valid in the current state, malformed, or unknown. |

## Typical flow

```
C1 -> FIND_GAME          S -> C1 SEARCHING
C2 -> FIND_GAME          S -> C2 SEARCHING
                         S -> C1 GAME_START WHITE Alice Bob   S -> C2 GAME_START BLACK Alice Bob
                         S -> both STATE rnbqkbnr/... (board) W 0
C1 -> MOVE e2 e4         S -> both STATE ... B 0
C2 -> MOVE e7 e5         S -> both STATE ... W 0
C1 -> OFFER_DRAW         S -> C2 DRAW_OFFERED
C2 -> DRAW_ANSWER ACCEPT S -> both GAME_OVER DRAW DRAW_AGREED
```

## Error handling rules

* Unknown / malformed message: `ERROR`, connection kept.
* Message that does not fit the state (move outside a game, second
  `FIND_GAME`, answering a non-existent draw offer...): `ERROR` or
  `MOVE_REJECTED`; game state is never changed.
* Client disconnects while searching: removed from the queue.
* Client disconnects in a game: opponent receives `GAME_OVER ... OPPONENT_DISCONNECTED` (they win).
* Closing the game window during an Online game is treated as resigning.
