-- =====================================================================================================================
--  RetroModern Engine
-- ---------------------------------------------------------------------------------------------------------------------
--  Author:      Marcel Ratajewski
--  Date:        2026-12-16
--  File:        Projects/TNRF/Scripts/Lua/WireStories.lua
--  Description: The Worcester Wire night edition. Story numbers are permanent addresses shared by both devices.
-- =====================================================================================================================

-- Append new reports at the end. Each pair of replies is a conversation with the first commenter.
return {
    { -- 1
        section="News", title="Mystery glow over the Severn", short="Mystery glow over the Severn",
        deck="Six lights split up over Worcester Bridge. One waited for a woman to finish her cigarette.",
        writer="June Dawson", ago="1 min", photo="river", caption="The Severn moments before the first sighting",
        body={
            "Rita Pell was halfway through a roll-up when the blue one came down to her level. She moved along the parapet to give it room. It moved along too.",
            "“I said, give us a minute, love. It did. Then it held out a little envelope. I told it I was only covering the shift.”",
            "Three other witnesses saw the lights fan out towards the cathedral, the railway and the Blackpole Road. One has sent us 46 photographs of his own chin.",
            "Kev, a local drone enthusiast, says he can account for one of the lights. His wife says she can account for his drone. It is in a bag of rice in the airing cupboard.",
            "At 11.58pm our advertising desk took a call about six lost gold rings. The caller paid for a week in advance. We have put the advert below in case the two things are connected."
        },
        comments={{"Barry, 63","Funny how there's money for this but they can't fill the potholes."},
            {"Rita P","It was a straight cigarette June. My sister reads this."},{"KevWR1","She's put it in basmati which is dearer than the drone."}},
        replies={{"I counted six.","You've counted the same one six times. My wife does that with pints."},
            {"It's got wings.","So has the bloody hospital. Still can't get in."}},
        poll="Would you let it into your house?", yes=13,
        link="sloptube/leak", cta="Watch the footage the council deleted twice"
    },
    { -- 2
        section="Traffic", title="Local man spots last bus home", short="Last bus home finally spotted",
        deck="A man waiting for the last bus to Warndon has found it in a photograph from 1998.",
        writer="Mo Field", ago="9 min", photo="bus", caption="Passengers are asked to stand well back from the past",
        body={
            "Les Boff was looking through old pictures of his wedding at the Guildhall when he noticed the destination board over his wife's left shoulder.",
            "“That's me dad running for it,” he said. “For 28 years we've been saying he walked out during the vows.”",
            "Passengers have been urged to remain at the stop in case the photographer took a second one. A replacement taxi is travelling the route without stopping, to establish where the bus has got to.",
            "Les has since tracked down the driver, who remembers the day very well. “Lovely wedding. Picked up a bloke in a carnation. Asked me to put my foot down.”"
        },
        comments={{"Debbie H","Shared in Kidderminster hun x"},{"Alan H","Deb I'm in St John's."},{"Debbie H","Shared in St John's x"}},
        replies={{"Which stop?","I can't say, we've had people turn up before x"},
            {"I'm on it now.","Please tell Alan to get milk in 1998 x"}},
        poll="Do you believe in public transport?", yes=2,
        link="onlyvans/3", cta="Need a lift? Barry has a van"
    },
    { -- 3
        section="News", title="Cathedral clock loses a minute", short="Cathedral loses a minute",
        deck="Staff have asked well-wishers to stop posting small batteries through the letterbox.",
        writer="Tom Sill", ago="Just in", photo="cathedral", caption="A second hand is helping with enquiries",
        body={
            "The first stroke of midnight sounded at 11.59pm. In the King’s Head, landlord Mick held the bell aloft for a full minute while a solicitor at the bar examined the terms of last orders.",
            "A recording made by Josh H appears to contain the missing sixty seconds. The Wire has listened to the entire tape. At 43 seconds there is a clunk followed by a man saying “Oh, for fuck's sake.”",
            "The minute may now be in a driveway in St Peter’s. A resident says she found it next to the recycling and would like it shifted before the school run.",
            "Anyone who left the pub at closing time is advised to go back in, finish their drink and leave again at once."
        },
        comments={{"KevWR1","My shift just got a minute longer. I will be taking a shit about this."},
            {"Binfluencer","It's on my drive. Bring gloves."},{"Mick at the King’s","The two lads who came back in owe me £9.20."}},
        replies={{"Check your payslip.","They've docked me for being early."},
            {"You in the union?","Only on a Wednesday. That's when the rep's on the till."}},
        poll="Was the missing minute billable?", yes=84,
        link="chatter/3", cta="The Wire investigates the 43-second mark"
    },
    { -- 4
        section="Homes", title="First riverside bungalow reaches Gloucester", short="Bungalow reaches Gloucester",
        deck="The two-bed left Worcester at dawn. It gained a life ring and £42,000 in value on the way.",
        writer="Lynn Barlow", ago="18 min", photo="flood", caption="The former location of 8 Willow Close",
        body={
            "A couple in Kempsey were woken by a doorbell at their bedroom window. By the time they got downstairs, the bay window, utility room and most of a conservatory had gone past.",
            "Estate agent Miles Snug says the bungalow remains an easy commute to Worcester provided you work from home and Worcester is not a requirement.",
            "It was under offer at Upton. By Tewkesbury the buyers had pulled out after a survey found evidence of damp in the loft.",
            "The vendor has agreed to leave the white goods, carpets and a surprised-looking bloke from the garden centre who was untangling his hose when we went to press."
        },
        comments={{"Donna, WR5","We offered full asking but the fucking thing kept moving."},
            {"Trevor","I'm in the shed. Is that on a separate deed?"},{"Miles S","Lovely to hear from you. Could you get a photo of the back?"}},
        replies={{"Did you get a survey?","Yes. Mostly depth readings."},
            {"Try a longer chain.","We did. Now there's nine of us buying it."}},
        poll="Is a mooring a parking space?", yes=79,
        link="rightmoan", cta="Search property within three nautical miles"
    },
    { -- 5
        section="Traffic", title="Council buys a second cone", short="City buys second cone",
        deck="The £18 purchase follows a £61,000 review of why the first one was always in the wrong place.",
        writer="Mo Field", ago="27 min", photo="road", caption="Foregate Street during the change of shift",
        body={
            "Worcester's two traffic cones will work alternate shifts at Foregate Street from Monday, with a ten-minute overlap at noon to discuss handover arrangements.",
            "Minutes of the roads panel show that a third cone was considered. Members feared drivers might try to go between them, creating a lane.",
            "The original cone has been promoted to Head of Diversion. Its salary is exempt from disclosure on the grounds that it is hollow.",
            "When the Wire arrived at the unveiling, the new cone was already missing. At 9.14pm a reader sent us a photograph of it on a student's head outside a kebab shop."
        },
        comments={{"Barry, 63","Second one's a bollard. Genuinely appalling journalism."},
            {"TrafficPat","It's a cone Barry. I was at the christening."},{"Barry, 63","Then where's the hole?"}},
        replies={{"Write to the editor.","I did. They offered me motoring."},{"How can you tell?","Put a hand up it. Same as a puppet."}},
        poll="Should both work on Sundays?", yes=69,
        link="linkedout/4", cta="See who got the contract"
    },
    { -- 6
        section="Food", title="Man finds sandwich beneath loyalty cards", short="Sandwich under loyalty cards",
        deck="A Worcester regular thought to have been eating paper for eleven months has described the discovery as a bit of a result.",
        writer="Kit Salt", ago="36 min", photo="market", caption="The queue for the Crumbs Club stamp counter",
        body={
            "It was a blue line across his cheese and pickle that prompted Brian Mole, 55, to take a closer look at his lunch.",
            "“I got as far as 'participating branches only' and thought, hang about, this is the same as yesterday's ham.”",
            "Beneath nine cards he found a complete sandwich. The filling was also paper. Crumbs Club apologised and offered Brian a stamp, taking him to within one visit of a loose crumb.",
            "Asked if the cards were safe to eat, a spokeswoman said no, then withdrew the remark pending a meeting with the margins team."
        },
        comments={{"Debbie H","Is there a gluten free one x"},{"FussyEater","Had mine on a slate. Very hard to cut."},
            {"Brian M","Do they take the stamp off if you bring it back up?"}},
        replies={{"Try the app.","Can't chew that hun x"},{"I've got ten stamps.","Lovely dear. Can you post this to Kidderminster x"}},
        poll="Would you eat the card?", yes=42,
        link="crumbs", cta="One jaw. Ten stamps. No surrender."
    },
    { -- 7
        section="Sport", title="Keeper booked for coming out of his area to move a Vauxhall", short="Keeper booked for moving his Corsa",
        deck="Tolladine Athletic were nine minutes from a first clean sheet in two years when the tannoy crackled into life.",
        writer="Eddie Crow", ago="48 min", photo="pitch", caption="The visitors scored into the empty net from 35 yards",
        body={
            "Keeper Lee Tripp recognised his registration number just as the visitors won a throw. A silver Corsa was blocking in the referee's wife, who needed to get to work.",
            "“I asked him if I could nip out. He said it was up to me. As I came back through the hedge he did me for leaving the field without permission.”",
            "Athletic lost 1-0. A club appeal will include dashcam footage showing Tripp got a hand to the ball on the way back, albeit from the wrong side of the net."
        },
        comments={{"Lee T","I'd still have got back if she hadn't made me wait while she reversed."},
            {"Sue Ref","Your handbrake needs looking at Lee."},{"AwayEndPete","First time I've seen a keeper get done at his near gate."}},
        replies={{"Where was the sub?","In the passenger seat. We'd come together."},{"Why didn't you appeal?","I did. They've sent me a parking form."}},
        poll="Should the goal stand?", yes=52,
        link="wire/22", cta="Where to park for the replay"
    },
    { -- 8
        section="Sport", title="Cricket club declares after salmon takes a catch at slip", short="Salmon takes catch at second slip",
        deck="A visiting batsman has asked to see the fish's registration papers after being given out for 98.",
        writer="Eddie Crow", ago="2 hr", photo="flood", caption="Conditions at the riverside end before tea",
        body={
            "It was a thick edge, a short leap and, according to umpire Clive Bell, a perfectly clean take. The fish left the ground via a gap under the sightscreen.",
            "The captains spent 25 minutes with the laws of cricket and a further ten on the phone to a bloke at a tackle shop.",
            "In the book, the dismissal now reads caught S. Almon, bowled Price. Artist Pat Wright has volunteered to add a small ladder to the honours board."
        },
        comments={{"LongOnRon","Funny how it's always the same clubs can afford overseas players."},
            {"Phil98","It didn't have control of its own movement."},{"Clive B","You were halfway to the pavilion before I put the finger up Phil."}},
        replies={{"Local lad surely?","Spends half the year in Canada."},{"Could be a trout.","Then we've dropped the wrong bloke."}},
        poll="Would you have walked?", yes=37,
        link="wire/4", cta="Where the pavilion is expected to make land"
    },
    { -- 9
        section="Sport", title="Last man in city fun run stops for pint and wins age category", short="Last runner wins after pub stop",
        deck="By the time Ron got to the finish his birthday had moved him into the over-70s.",
        writer="Eddie Crow", ago="4 hr", photo="pub", caption="Ron described the pub as a drinks station",
        body={
            "Ron Gale was 69 when he set off from the racecourse on Saturday. He broke for a quick half at Pitchcroft, got talking about sheds and crossed the line at six minutes past midnight.",
            "His closest rival in the new age group had gone home with the tape, so Ron finished through a pair of tights held up by two women from a hen party.",
            "“Some of the lads are saying I planned it. I did plan to have a pint. I had absolutely no intention of running.”"
        },
        comments={{"SuePace","He's taken a place off a proper athlete."},{"Ron G","There were 80 places left Sue."},
            {"SuePace","I meant in the pub. That's where my bag was."}},
        replies={{"How fast did you go?","Twenty minutes flat once I'd seen his hand near my handbag."},
            {"Did you get a medal?","They gave me a banana with his name on it."}},
        poll="Does the pint count as hydration?", yes=91,
        link="wire/11", cta="What else is on at the King's Head"
    },
    { -- 10
        section="Sport", title="Gull completes hat-trick before half-time at Perdiswell", short="Match ball awarded to hungry gull",
        deck="Three pies, two stands and a short stoppage to check on a steward.",
        writer="Eddie Crow", ago="6 hr", photo="gull", caption="The bird declined to come down for the presentation",
        body={
            "A gull known locally as Graham took steak and kidney in the sixth minute, chicken and mushroom on the quarter-hour and a vegan lattice just before the whistle.",
            "There was a brief scare when the linesman raised his flag. He was trying to get a bit of pastry out of his ear.",
            "Graham has been offered a trial at the club. The manager said it had been a pleasure to watch somebody attack a cross."
        },
        comments={{"Debbie H","That's his brother Colin x"},{"Pieman","Graham has one foot. This one undid the box."},
            {"GrahamWR3","Please stop tagging me. I'm at a funeral."}},
        replies={{"How can you tell?","Colin eats round the peas x"},{"Is he friendly?","He'll take your hand off for a tenner x"}},
        poll="Should Graham start on Saturday?", yes=96,
        link="wire/16", cta="Graham's next target is four feet long"
    },
    { -- 11
        section="What's On", title="Pub quiz in chaos as every team brings the same divorced dad", short="Six quiz teams book the same dad",
        deck="A custody rota will determine who gets Nigel for Thursday's music round.",
        writer="Nell Shaw", ago="57 min", photo="pub", caption="Doors at seven. Nigel from quarter past.",
        body={
            "Six teams had independently invited Nigel Preece, 58, to the King's Head after seeing him identify a B-side by the colour of the sleeve.",
            "Nigel will move one table clockwise after every round. He may use the gents during picture questions provided nobody follows him in with a sheet.",
            "It is £2 a head and the winners take the pot. Nigel has asked anyone with a spare seat in the car to let him know. All six teams assumed one of the others was taking him home."
        },
        comments={{"Nige","I've had a lovely evening reading all this in the car park."},{"QuizAnne","He's useless on sport."},
            {"Nige","I was with the other team when you asked me."}},
        replies={{"Need a lift?","Very kind. Are we going past my ex's? I've got a slow cooker for her."},
            {"What's the capital of Peru?","Two quid."}},
        poll="Would you share Nigel?", yes=24,
        link="plenty", cta="Find a specialist for the singles round"
    },
    { -- 12
        section="What's On", title="Worcester's first silent disco for people who want a proper row", short="Silent disco adds domestic channel",
        deck="Choose from house, garage or a couple from Droitwich trying to get a wardrobe up the stairs.",
        writer="Nell Shaw", ago="3 hr", photo="street", caption="Saturday night off Friar Street. Last admission at eleven.",
        body={
            "Clubbers at The Landing can switch to channel three on Saturday for the original 47-minute recording of Pam and Ray attempting the turn on the half-landing.",
            "The first big drop comes at 19 minutes, followed by the sound of Ray trying to get his wedding ring out of the plaster.",
            "Tickets are £8. Pam is on the door and says anyone suggesting they take the bloody doors off is welcome to try. It's still up there."
        },
        comments={{"Ray","I said from the start we should go through the window."},{"Pam","YOU SAID IT WAS FLAT PACK."}},
        replies={{"Was it flat pack?","It was by the end."},{"Any support act?","Her mum. Forty minutes on what her first husband would've done."}},
        poll="Would you buy the extended mix?", yes=65,
        link="mumsthreat/2", cta="More practical advice for moving large items"
    },
    { -- 13
        section="What's On", title="We queued for the mystery stall at the night market so you don't have to", short="What's at the front of that queue?",
        deck="Our reporter took a flask, £20 and a firm view on people who join their mates halfway up.",
        writer="Nell Shaw", ago="5 hr", photo="market", caption="The queue doubled back twice beside the Guildhall",
        body={
            "At 6.10pm a woman ahead of me said it was fresh doughnuts. By seven, the lad behind me was certain we were getting a tiny portrait of a dog in military uniform.",
            "At 7.26pm I reached a folding table. A man took £3 and gave me a numbered ticket. On the other side of the table a woman called out my number and took it back.",
            "I asked if that was it. He said yes. The relief was extraordinary. I went round again with my sister."
        },
        comments={{"Sheila S","We booked the fast pass and it was over much too soon."},{"KevWR1","Is there a queue for refunds?"},
            {"Sheila S","Yes but that costs more."}},
        replies={{"How quick was it?","Straight in. Missed the whole atmosphere."},{"Would you go again?","Already in it. Lovely bunch tonight."}},
        poll="Would you pay to skip the queue?", yes=12,
        link="linkedout/2", cta="Meet the founder of Have A Sit Down"
    },
    { -- 14
        section="What's On", title="New ghost walk takes in six shops where you used to be able to buy trousers", short="Ghost walk visits six lost trouser shops",
        deck="A till bell, the smell of new carpet and a voice asking if you're all right for sizes.",
        writer="Nell Shaw", ago="1 day", photo="town", caption="Meet outside the old shop, now the other vape shop",
        body={
            "Guide Val leads the new Friday tour from the Cross at dusk. At each empty unit she holds a carrier bag up against the glass so you can picture how it was.",
            "There were tears at the third stop when Val produced a pair of Farahs with the little spare button still in its envelope.",
            "The walk ends in a fitting room mirror rescued from a skip. Stand a foot to the left and you can see your dad sitting outside on the little stool, checking his watch."
        },
        comments={{"Mick B","My dad's still there. Mum went to get a different length in 1987."},
            {"Val","Bring his ticket on Friday, love. We'll have a look upstairs."}},
        replies={{"What size?","He was a medium when we left him."},{"Have you tried lost property?","They gave me somebody else's dad."}},
        poll="Do you miss the little stool?", yes=88,
        link="wire/2", cta="A second father has turned up in a wedding photo"
    },
    { -- 15
        section="Food", title="Where does the £10.71 on top of a £6.99 burger go?", short="We follow the money in a £17.70 burger",
        deck="The Wire ordered a single chicken burger from Blackpole and caught up with the man whose wellbeing costs £1.25.",
        writer="Kit Salt", ago="16 min", photo="burger", caption="A Cluck Off chicken burger before fees",
        body={
            "Delivery was £3.49. Service came to £1.99, the small order fee was £2.50 and restaurant support was 99p. We were charged 49p for processing those charges.",
            "That left £1.25 for Darren's wellbeing. We put it to Darren as he stood on the step. He looked at the receipt for a long time, then asked if he could take it home to show his wife.",
            "MealDealers says the sum pays for a wellness facility available to every rider. We found it on Darren's phone under Settings. It is a picture of a bench.",
            "We tipped him £2 in cash. He used it to get the front wheel of his bike back out of the rack."
        },
        comments={{"Darren P","Can you blur my order number? They've asked me to repay the two quid."},
            {"Head of Seating","We are thrilled to have supplied the bench."},{"Darren P","It's got a watermark on it."}},
        replies={{"Was the burger hot?","It was when I was leaning on it."},{"Can I tip you direct?","Leave a pound under a plant pot. Tell me which one this time."}},
        poll="Should Darren get the £1.25?", yes=98,
        link="mealdealers", cta="Order the exact same burger. We get 8p."
    },
    { -- 16
        section="Food", title="We tried the four-foot chip that feeds a family of four lengthways", short="We tried Worcester's four-foot chip",
        deck="The chip arrived through the letterbox and kept coming.",
        writer="Kit Salt", ago="2 hr", photo="chips", caption="A section of the chip near the vinegar end",
        body={
            "At £3.49 it is the cheapest hot meal on the Blackpole menu. You do need a clear run from the front door to the kitchen.",
            "We ate it on the landing with a neighbour, who did the other end. My first six inches were superb. His were still in the van.",
            "Things fell apart in the middle, where somebody had used a short length of cocktail stick to marry two perfectly ordinary two-foot chips. I have written to trading standards."
        },
        comments={{"GrahamWR3","For the last time I am a man with a mortgage. Stop sending me this."},
            {"Pieman","Try it with curry sauce in a gutter."}},
        replies={{"Sorry Graham.","It's OK. You've caught me on a bad day."},{"Do you want the end?","Which end?"}},
        poll="Is that two chips?", yes=82,
        link="wire/10", cta="Why everyone is sending this story to Graham"
    },
    { -- 17
        section="Food", title="Five restaurants, one bloke in a shed and a very busy laminator", short="All five takeaways led to the same shed",
        deck="Our takeaway awards took an awkward turn when all five finalists asked to borrow the same tie.",
        writer="Kit Salt", ago="5 hr", photo="van", caption="The fleet serving all five branches",
        body={
            "Smash Daddy, Seoul Brother, The Dirty Hen, Mother Clucker and Plant Based Pete share an address, a chef and a surprisingly distinctive loose hair.",
            "Pete showed us his kitchens. He has a shelf for each one. The Italian place shut last month when the bracket went.",
            "There was genuine pride as he accepted the award for best newcomer. Asked which of his other businesses he would take to the regional final, Pete said he was going as his wife. She gets free parking."
        },
        comments={{"Pete","The hair was on the scanner. It's on every menu."},{"Mrs Pete","You said you were taking me."}},
        replies={{"Do you cater for weddings?","Yes. Both sides, if you want to keep them apart."},{"Do you have a kids' menu?","I can have one in about a minute."}},
        poll="Should Pete get all five trophies?", yes=71,
        link="mealdealers", cta="Try the ghost kitchen special"
    },
    { -- 18
        section="Food", title="Pub names bloke who keeps taking the little pot of peas home", short="Pub appeals for return of 83 ramekins",
        deck="A forgiving landlord has left a box outside for an anonymous return. He's put STEVE on the box.",
        writer="Kit Salt", ago="1 day", photo="pub", caption="The King's Head has switched to loose peas",
        body={
            "The King’s Head is down to its last four white pots. Landlord Mick says he let it go for the first year because Steve always brought his mum in for lunch.",
            "“She's lovely. Asks after the kids. Then I saw a picture of their garden on the open gardens website and the little sod's done an entire rockery.”",
            "We visited Steve, who denies taking the pots. He made us tea. There was a tiny cactus in the sugar bowl."
        },
        comments={{"Steve","I've eaten 83 fish dinners. Surely there's a point at which a man owns a pot."},
            {"Mick at the King’s","There is Steve. It's when he buys one."}},
        replies={{"What about the forks?","Those grow tomatoes."},{"Can we see the garden?","Sunday from two. Entry is a little pot."}},
        poll="Does the pot come with the meal?", yes=34,
        link="wire/6", cta="A loyalty scheme with a smaller reward"
    },
    { -- 19
        section="Homes", title="Tenant spots his own back on rental site while sitting at desk", short="Man finds himself included in £1,450 rent",
        deck="A third-floor flat in WR4 was listed during the gap between two bank transfers.",
        writer="Lynn Barlow", ago="22 min", photo="flats", caption="The flat comes with a dedicated workspace. It is in use.",
        body={
            "The listing offers a furnished one-bed with a printer, a double bed and a man in a chair who can be moved by pressing the right button.",
            "We asked the agent whether the man had consented to the photographs. A negotiator said he had sat very still for them.",
            "A prospective tenant has already asked if the man can stay. “I work from home. It would be nice to have someone to watch my Teams dot while I go for a piss.”",
            "Rightmoan has since moved the property from Furnished to Bills Shared."
        },
        comments={{"Miles S","Viewings are strictly by appointment. Please stop waving from the road."},
            {"MrsCrumpet","What's the printer like?"},{"TonerLow","There's a queue for it."}},
        replies={{"That's my chair.","Can we put you down as a sitting tenant?"},{"Can I book a viewing?","Certainly. Would you be in to let yourself in?"}},
        poll="Should the man get a share of the rent?", yes=97,
        link="rightmoan/2", cta="Arrange a viewing of the executive one-bed"
    },
    { -- 20
        section="Homes", title="New £625 studio comes with direct trains to Birmingham", short="£625 studio has excellent rail links",
        deck="The viewing lasted four minutes. We had to stand up twice to let people get their bags.",
        writer="Lynn Barlow", ago="7 hr", photo="station", caption="The bedroom doubles as a waiting room",
        body={
            "It is rare to find a flat at Foregate Street with its own tannoy. The bed has a metal armrest halfway down it and a man selling coffee at the foot.",
            "The agent made much of the property's security. A camera covers the front, a camera covers the back and a white line indicates where the living room ends.",
            "We asked how warm it gets. He said the 8.12 gives off a tremendous amount of heat if you stand close to the engine."
        },
        comments={{"Ian Lettings","The armrest divides the living and sleeping areas."},{"Les B","Is there room for a second person?"},
            {"Ian Lettings","At peak times you may find as many as nine."}},
        replies={{"What about the deposit?","One month's rent and a return to Shrub Hill."},{"Do the windows open?","There is always fresh air."}},
        poll="Could you sleep through the announcements?", yes=46,
        link="wire/classifieds", cta="See Ian's advert in the small ads"
    },
    { -- 21
        section="Homes", title="Row over whether Worcester landing is a flat enters third year", short="Landlord insists landing is a flat",
        deck="Two neighbours have to walk through the £995 apartment to put the bins out.",
        writer="Lynn Barlow", ago="2 days", photo="flats", caption="Both front doors open into the same kitchen",
        body={
            "A site visit by the housing panel was delayed after the chairman mistook the property for the way to the property and walked straight through it.",
            "Tenant Gill has marked the bedroom with a bath mat. A small square of carpet by the lift serves as an office except on Wednesdays when the window cleaner needs the plug.",
            "There was a rare moment of agreement over the panoramic view. When a neighbour takes a delivery, Gill can see right through to the Malverns."
        },
        comments={{"Gill","Had to get dressed three times yesterday. Postman kept missing the door."},
            {"Miles S","A tremendous sense of community."}},
        replies={{"Can you put a lock on it?","I did. Locked the entire third floor in."},{"Got a spare room?","Come up one flight and see."}},
        poll="Is a landing a flat?", yes=7,
        link="rightmoan/1", cta="See the floor plan for the riverside landing"
    },
    { -- 22
        section="Traffic", title="We found a free parking space in Worcester and will take its location to the grave", short="Where to park for free in Worcester",
        deck="After three days circling the city we can confirm one exists.",
        writer="Mo Field", ago="3 hr", photo="street", caption="A different street, for obvious reasons",
        body={
            "It is wide enough for a family car, there are no yellow lines and the nearest shop is about the distance you could throw a bag of sugar. We have said too much.",
            "The editor asked for a map. I told him precisely where he could stick a map. For the first time in eleven years at this paper I am making money by coming to work.",
            "Editor's note. Mo has been suspended on full pay. We will publish the address as soon as she moves her car."
        },
        comments={{"Barry, 63","You can see the street sign in the reflection on her glasses in the staff photo."},
            {"Mo Field","Can somebody on the desk PLEASE take my head off this."}},
        replies={{"Where is it?","Just sold the coordinates to a man with a Corsa."},{"It's a disabled bay.","You're looking at my other lens."}},
        poll="Should we print the address?", yes=87,
        link="wire/7", cta="The perils of parking at the football"
    },
    { -- 23
        section="Traffic", title="Crowd cheers punctual train until guard asks what day it is", short="On-time train was Tuesday's 5.42",
        deck="Footage of the 11.06pm at Foregate Street has been viewed 78 times. We spoke to the family responsible for 73 of them.",
        writer="Tom Sill", ago="42 min", photo="station", caption="There was a short round of applause on the platform",
        body={
            "“Dad was on his feet,” said the man behind the camera. “Mum was crying. She's been filming trains here since before I was born. This was the first time she'd had to put her tea down.”",
            "The guard stepped out, checked his watch and asked a passing student if the bins had gone out yet.",
            "An operator has since confirmed the train was Tuesday's 5.42pm. It apologised for the confusion and for any onward connections passengers may inadvertently have made."
        },
        comments={{"ForegateFan94","Dad's going to be gutted when he gets off."},{"Clive B","I was on that. Read a whole book."}},
        replies={{"Where's he going?","Just down to Shrub Hill. We've packed for two nights."},{"Were you really born there?","Mum says between platforms."}},
        poll="Did you clap?", yes=61,
        link="sloptube/train", cta="Watch the moment Dad stood up"
    },
    { -- 24
        section="Traffic", title="Bridge reopens after two polite drivers wave each other on for 38 minutes", short="Polite drivers bring city to standstill",
        deck="The breakthrough came when a passenger got out and walked backwards, miming the arrival of a larger car.",
        writer="Tom Sill", ago="5 hr", photo="bridge", caption="Traffic began moving again shortly after tea",
        body={
            "What began as a quick flash of headlights at the bridge became a full exchange of open palms, head shakes and, at one point, a tiny bow.",
            "Both drivers later said the other had looked so pleased with himself that there was no fucking way he was getting the satisfaction.",
            "They have since exchanged details. Both would like to buy the other a pint. The King's Head has asked them to pay separately in advance."
        },
        comments={{"TrafficPat","Five emergency vehicles got through. They waved them all back to say thank you."},
            {"Nige","They were still holding the pub door for each other when I left."}},
        replies={{"Who went first?","A bloke on a bike with a burger."},{"Any injuries?","One repetitive strain."}},
        poll="Would you have gone first?", yes=53,
        link="linkedout/5", cta="Meet the rider who got through"
    },
    { -- 25
        section="News", title="We asked a Worcester drone pilot for his side of the story. He gave us four.", short="Drone pilot changes story for fourth time",
        deck="Kev has variously placed his aircraft over the river, in it, up a tree and at home in a bag of rice.",
        writer="June Dawson", ago="Just in", photo="clouds", caption="An area in which Kev is fairly sure he was flying",
        body={
            "On the phone, Kev said the blue light was his drone. On Chatter he asked for help fishing it out. On a dating site he told our reporter it was in a tree.",
            "A woman at the address gave us a bag of rice containing a television remote. She is his sister. We apologise for referring to her as his wife in our earlier coverage. So, we understand, does Kev.",
            "He has now sent us a live feed from the aircraft. It shows the back of a man's head, an airing cupboard and, occasionally, a reporter from the Worcester Wire."
        },
        comments={{"KevWR1","I'm entitled to a private life."},{"June Dawson","Kev you tagged us in your bath."},
            {"KevWR1","I was testing the waterproof housing."}},
        replies={{"What make is it?","The remote's a universal."},{"Did you get a date?","You're the fourth journalist."}},
        poll="Do you believe Kev?", yes=4,
        link="plenty/p2", cta="Ask Kev about the drone yourself"
    },
    { -- 26
        section="News", title="Barry offers free van to anyone who can get his hose out", short="£40 hose comes with a free van",
        deck="The same ad has appeared in our window every Thursday since 2017. We sent someone round.",
        writer="June Dawson", ago="2 hr", photo="van", caption="Buyer to collect the whole arrangement",
        body={
            "Barry, 63, shut the pressure washer hose in the sliding door while washing the van. He still owes £5,000 on one of the two items. His wife Debbie has been very clear which.",
            "We asked why he didn't cut the hose. Barry took us inside, made us a cup of tea and got the invoice out for the hose.",
            "The highest offer to date is a tortoise. Barry already owns its brother and worries that having the two together again would undo a lot of good work."
        },
        comments={{"Barry, 63","I never said free van. You have to buy the hose."},{"Debbie H","I'll pay you to have him x"},
            {"TortoiseKev","They're both girls Barry."}},
        replies={{"Can I see the invoice?","Milk? Sugar?"},{"I'll give you £35.","Come round. Bring a hacksaw and don't let her see it."}},
        poll="Would you cut the hose?", yes=95,
        link="onlyvans/3", cta="Make Barry an offer"
    },
    { -- 27
        section="News", title="Man who took every photo of a Worcester doormat receives award", short="Rider honoured for 10,000 doormat photos",
        deck="Darren P has spent four years documenting what people in the city like to wipe their feet on.",
        writer="Nell Shaw", ago="6 hr", photo="flats", caption="The third floor appears 116 times in Darren's work",
        body={
            "The delivery rider's first exhibition opens on Friday. Every photograph features a doorstep, a paper bag and the very end of his left trainer.",
            "The centrepiece is a sequence of 19 images in which a mat reading GO AWAY gradually gives way to a smaller mat reading PLEASE KNOCK, BABY ASLEEP.",
            "“You see people move in together,” Darren said. “Then you see the baby. Then one day it's one portion again and you're at a block of flats with a new code.”",
            "His employer has marked his 10,000th delivery with an animation of him getting back on the bike."
        },
        comments={{"Darren P","Anyone got a lift to the opening? My bike's in the exhibition."},
            {"Gill","You got the best side of my flat."},{"Nell Shaw","He gave me the print of my old house. Thanks Darren."}},
        replies={{"I'll come and get you.","Cheers mate. I'll wait outside and send a photo."},{"Do you sell prints?","Yes but you have to pick them up. I have limits."}},
        poll="Would you put one up at home?", yes=73,
        link="linkedout/5", cta="Congratulate Darren on his milestone"
    },
    { -- 28
        section="News", title="Correction over our correction to last week's correction", short="A personal apology from the editor",
        deck="We have been contacted once again by Graham of Worcester.",
        writer="Ed Foote", ago="1 day", photo="gull", caption="This is the bird. We hope this clears things up.",
        body={
            "An earlier edition described Graham, 42, as a large coastal bird capable of drinking seawater. A photograph supplied to us in good faith showed Graham at a wedding in Tenby.",
            "In seeking to put the matter right we described Graham as happily married with two children. That is the gull.",
            "Graham has accepted our apology and asked for privacy at this difficult time. His full interview, including a tour of his kitchen, appears on Sunday."
        },
        comments={{"GrahamWR3","For Christ's sake."},{"Debbie H","Lovely photo of you though hun x"},
            {"GrahamWR3","THAT IS THE FUCKING BIRD."}},
        replies={{"Are you free on Sunday?","I've got a kitchen to clean."},{"What about Colin?","For legal reasons I can't discuss the nest."}},
        poll="Have we made things worse?", yes=98,
        link="wire/10", cta="Read our latest coverage from the pie stand"
    },
}
