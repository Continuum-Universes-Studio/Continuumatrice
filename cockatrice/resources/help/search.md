@page search_syntax_help Card Search Help

## Search cards in Continuumatrice

Type a name to find cards. To search another field, use <b>field:value</b>. Click any example to put it in the search box. Text values ignore letter case; write field names as shown. Examples may return no results if your card database has no matching cards or the field is absent.

<dl>
<dt>Card name and rules text</dt>
<dd><a href="#dragon">dragon</a> — name contains “dragon”.</dd>
<dd><a href="#%22solar knight%22">"solar knight"</a> — name contains that exact phrase.</dd>
<dd><a href="#o:draw">o:draw</a> — rules text contains “draw”.</dd>
<dd><a href="#o:%22gain Essence%22">o:"gain Essence"</a> — rules text contains that phrase.</dd>

<dt>Card type, faction, and keywords</dt>
<dd><a href="#type:Action">type:Action</a> (or <a href="#t:Action">t:Action</a>) — card type includes the word “Action”.</dd>
<dd><a href="#faction:%22Imperial Coalition%22">faction:"Imperial Coalition"</a> — faction contains that phrase.</dd>
<dd><a href="#keyword:Ward">keyword:Ward</a> — one of the card's comma-separated keywords contains “Ward”. <b>keywords:</b> also works.</dd>

<dt>Essence printed on the card</dt>
<dd><a href="#essence:G">essence:G</a> — recorded Essence identity contains <b>G (Bloodstone)</b>.</dd>
<dd><a href="#essence:Q">essence:Q</a> — recorded Essence identity contains <b>Q (Sunstone)</b>.</dd>
<dd><a href="#essencecost:{G}">essencecost:{G}</a> — authored cost contains a Bloodstone symbol.</dd>
<dd><a href="#essencevalue%3E=3">essencevalue&gt;=3</a> — recorded numeric Essence value is at least 3.</dd>
<dd><small>These search card data, not your available Essence during a match. Essence value is an authored field; it is not calculated from Essence cost.</small></dd>

<dt>Combat stats</dt>
<dd><a href="#attack%3E=4">attack&gt;=4</a> — Attack is 4 or higher. <b>atk:</b> is a shorter spelling of <b>attack:</b>.</dd>
<dd><a href="#armour:2">armour:2</a> (or <a href="#armor:2">armor:2</a>) — Armour equals 2.</dd>
<dd><a href="#hp%3C5">hp&lt;5</a> (or <a href="#health%3C5">health&lt;5</a>) — Health is below 5.</dd>

<dt>Printings and custom properties</dt>
<dd><a href="#set:ABC">set:ABC</a> — printed in the set with code ABC; replace ABC with your set code.</dd>
<dd><a href="#r:rare">r:rare</a> — a printing has the rarity “rare”. For a custom rarity with spaces, use quotes: <a href="#r:%22Mega Rare%22">r:"Mega Rare"</a>.</dd>
<dd><a href="#gender:%22sex female%22">gender:"sex female"</a> — a card's imported <b>gender</b> property contains that value. Other imported text fields work as <b>field:value</b>; numeric fields support comparisons such as <b>field&gt;=3</b>. Property keys use their imported names.</dd>

<dt>Combine searches</dt>
<dd><a href="#type:Action keyword:Ward">type:Action keyword:Ward</a> — both conditions must match. An explicit <b>AND</b> also works.</dd>
<dd><a href="#faction:Imperial OR faction:Free">faction:Imperial OR faction:Free</a> — either condition matches. Write <b>OR</b> in uppercase.</dd>
<dd><a href="#type:Action -keyword:Ward">type:Action -keyword:Ward</a> — Actions without Ward. <b>NOT</b> also works.</dd>
<dd><a href="#type:Action (essence:G OR essence:Q)">type:Action (essence:G OR essence:Q)</a> — group alternatives with parentheses.</dd>
<dd><a href="#o:/gain .* Essence/">o:/gain .* Essence/</a> — advanced: use a regular expression between slashes to match rules text.</dd>
</dl>

<p><b>Tip:</b> Values containing spaces need quotes to search as one phrase. If you type two unquoted words, both must match, and they need not be adjacent. <b>c:</b> and <b>ci:</b> are inherited MTG color filters; use <b>essence:</b> for Continuumatrice cards.</p>
