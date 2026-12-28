# On ArcaOS: builds the packages that get published into publish/ and indexes them.
export PATH="C:/usr/bin;C:/OS2;$PATH" UNIXROOT=C: TZ=UTC0   # for rpmbuild only; never index with this (see build notes)
P=D:/Projects/Qt/OS2Play
URL=https://github.com/OS2World/OS2Play/releases/download/packages/
cd $P
sh packages/build_games.sh `cat catalogue/published.txt | tr -d '\r'` os2play-catalogue < /dev/null || exit 1
for s in os2play os2play-repo; do
  rpmbuild -bb --target=pentium4 --define "_rpmdir $P/repo" --define "_builddir C:/rpmbuild/BUILD" \
    --define "_buildrootdir C:/rpmbuild/BUILDROOT" packaging/$s.spec < /dev/null > packaging/$s.log 2>&1 || { echo FAIL $s; exit 1; }
  echo ok $s
done
