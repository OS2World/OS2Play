# GENERATED. On ArcaOS: sh build_games.sh [id ...]   (no ids: all games)
export UNIXROOT=${UNIXROOT:-C:} TZ=UTC0
P=D:/Projects/Qt/OS2Play
[ $# -gt 0 ] || set -- qball windys cines cutechess cutegomoku fairseabattle gameoflife gameshub libremines minesweeper pege pegsolitaire pentobi qcheckers quackle samegame stackandconquer tttfh q5go qtwister hearts multilotek openpref patience pokerth qbriscola qsolocards nemnem qeodart bloqus blubbels colorcode connect connectagram cutemaze glpeces gottet hexglass hexalate jag minefield qnetwalk qtmind qtdigits qtpairs serptrain puzzles simsu sudokuqt suqoku tanglet tetzle tubularix wimsudoku iqpuzzle npuzzle airstrike amphetamine anarch barrage blobwars bomberclone circuslinux davegnukem defendguin donceferino edgar formido gilbert icebreaker jumpnbump kobodeluxe kuklomenos lbreakouthd luola madbomber powermanga rockdodger sdlinvaders sdlroids sopwith supertux tennix vectoroids zatacka sdlzombies xrick abe meritous lopan marryampic2 gravitation passage 2h4u 54321 alizarintetris amoebax anagramarama atomiks berusky biniax2 cuyo einstein fishfillets gemdropx hexahop ltris rili snakeme syasokoban syasokoban2 tileworld2 tinytrispc wizznic 2pong mirrormagic rocksndiamonds toppler yape dd2 caph zeropoint xbill cdogs os2play-catalogue
fail=0
for g in "$@"; do
  if rpmbuild -bb --target=pentium4 --define "_rpmdir $P/repo" --define "_builddir C:/rpmbuild/BUILD" \
       --define "_buildrootdir C:/rpmbuild/BUILDROOT" $P/packages/$g.spec > $P/packages/$g.log 2>&1
  then echo "ok   $g"; rm -f $P/packages/$g.log
  else echo "FAIL $g (packages/$g.log)"; fail=1
  fi
done
exit $fail
