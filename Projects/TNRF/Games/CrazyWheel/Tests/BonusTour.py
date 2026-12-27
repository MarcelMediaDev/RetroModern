# ======================================================================================================================
#  RetroModern Engine
# ----------------------------------------------------------------------------------------------------------------------
#  Author:      Marcel Ratajewski
#  Date:        2026-12-26
#  File:        Projects/TNRF/Games/CrazyWheel/Tests/BonusTour.py
#  Description: Stage a standalone Dev rehearsal cycling the four bonus tickets in table order.
# ======================================================================================================================

"""Run with python -B. Open the printed project in the existing Dev runtime."""

from filecmp import cmp
from pathlib import Path
from tempfile import TemporaryDirectory

from ScreenReview import GAME, PREVIEW
from StudioReview import check_layout, fixture


BONUSES = ("Payday", "Pink Slip", "The Vault", "Blast Off")
DESTINATION = PREVIEW / "BonusTour"

# Advance only when Bets.open advances the round. The presenter, reels,
# bonus draws, player selections and settlement still use the real show.
TOUR = """local Bets = require("Bets")
Table.duration = 4
local tour = {@sectors@}
local function tourPocket(self)
    return tour[1 + (self.book.round-1) % #tour]
end

local function ticket(self)
    local b = self.book
    local id = Bets.id(Reels.outcome(tourPocket(self)))
    Bets.refill(b)
    assert(Bets.select(b, b.balance >= Bets.chips[4] and 4 or 1))
    assert(Bets.add(b,id))
    self.feed[1] = "Bonus tour   /   "..Bets.names[id]
end

local function start(self)
    self.pocket, self.variation = tourPocket(self), math.random()"""


def stage():
    source = GAME / "CrazyWheel.rmproject"
    pockets = check_layout(source)["pockets"]
    sectors = ", ".join(str(pockets.index(name) + 1) for name in BONUSES)
    draws = (
        ("local function start(self)\n"
         "    -- Each draw is independent. The wheel never rerolls to match the drums.\n"
         "    self.pocket, self.variation = Reels.draw(self.session and self.session.savedPocket)",
         TOUR.replace("@sectors@", sectors)),
        ("    Table.new(self)", "    Table.new(self)\n    ticket(self)"),
        ("    if Table.input(self,dt) then start(self) end",
         "    local round = self.book.round\n"
         "    if Table.input(self,dt) then start(self)\n"
         "    elseif self.book.round ~= round then ticket(self) end"),
    )
    PREVIEW.mkdir(parents=True, exist_ok=True)
    with TemporaryDirectory(dir=PREVIEW) as scratch:
        project = fixture(source, Path(scratch) / "Tour", draws)
        # Atomically refresh changed files only, preserving every sidecar.
        for path in project.parent.rglob("*"):
            if path.is_file():
                target = DESTINATION / path.relative_to(project.parent)
                if target.is_file() and cmp(path, target, shallow=False):
                    continue
                target.parent.mkdir(parents=True, exist_ok=True)
                path.replace(target)
    return DESTINATION / source.name


if __name__ == "__main__":
    print(stage())
    print(" -> ".join(BONUSES), "(loop)")
